// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Contexts read from the keywords: the first rule that matches wins, case and accents do not matter, the other source
// fills the gaps, and a keyword no rule lists is reported without being an error.
#include <string>
#include <vector>

#include "check.h"
#include "sillage/context_rules.h"

using namespace sillage;

namespace {

Photo shot(Value<std::vector<std::string>> keywords, Value<std::string> folderContext = Value<std::string>::absent()) {
    Photo p;
    p.keywords = std::move(keywords);
    p.context = std::move(folderContext);
    return p;
}

Value<std::vector<std::string>> kw(std::vector<std::string> v) { return Value<std::vector<std::string>>::known(std::move(v)); }

std::string contextOf(const Dataset& d, std::size_t i) { return d.context.known(i) ? d.context.text(i) : "(" + std::string(d.context.state(i) == State::Unusable ? "unusable" : "absent") + ")"; }

}  // namespace

int main() {
    DatasetBuilder b;
    b.add(shot(kw({"Bordeaux", "Voyage", "Architecture"})));                              // 0: two rules match, the first wins
    b.add(shot(kw({"vacances"})));                                                        // 1: another spelling of a keyword of the same rule
    b.add(shot(kw({"\xC3\x89v\xC3\xA9nement"})));                                         // 2: accents (Evenement)
    b.add(shot(kw({"Chat", "Jardin"})));                                                  // 3: no rule lists them
    b.add(shot(kw({})));                                                                  // 4: a known empty list
    b.add(shot(Value<std::vector<std::string>>::absent()));                               // 5: keywords unknown
    b.add(shot(Value<std::vector<std::string>>::unusable()));                             // 6: an unreadable sidecar
    b.add(shot(kw({"Chat"}), Value<std::string>::known("LIBRE")));                        // 7: nothing from the keywords, a folder context
    b.add(shot(kw({"Voyage"}), Value<std::string>::known("MISSION")));                    // 8: both say something
    b.add(shot(Value<std::vector<std::string>>::absent(), Value<std::string>::known("EVENEMENT")));  // 9: only the folder
    const DatasetPtr raw = b.build();

    // Without a rule, the context is the one of the folder context files.
    CHECK(!raw->keywordRules);
    CHECK_EQ(contextOf(*raw, 7), std::string("LIBRE"));
    CHECK_EQ(contextOf(*raw, 0), std::string("(absent)"));

    ContextRules rules;
    rules.rules = {{"Deplacements", {"Voyage", "Vacances", "Week-end"}}, {"Architecture", {"architecture", "Cathedrale"}}, {"Evenements", {"evenement"}}};
    const DatasetPtr d = applyContextRules(raw, rules);
    CHECK(d && d->keywordRules);
    CHECK(raw->context.size() == 10 && !raw->keywordRules);  // the source dataset is not touched
    CHECK_EQ(contextOf(*d, 0), std::string("Deplacements"));  // Voyage comes before Architecture in the list
    CHECK_EQ(contextOf(*d, 1), std::string("Deplacements"));  // "vacances" matches "Vacances"
    CHECK_EQ(contextOf(*d, 2), std::string("Evenements"));
    CHECK_EQ(contextOf(*d, 3), std::string("(absent)"));      // not listed: no context, keywords stay
    CHECK_EQ(contextOf(*d, 4), std::string("(absent)"));
    CHECK_EQ(contextOf(*d, 5), std::string("(absent)"));
    CHECK_EQ(contextOf(*d, 6), std::string("(unusable)"));    // the rules cannot tell from a sidecar nobody could read
    CHECK_EQ(contextOf(*d, 7), std::string("LIBRE"));         // the folder fills what the keywords leave
    CHECK_EQ(contextOf(*d, 8), std::string("Deplacements"));  // keywords first by default
    CHECK_EQ(contextOf(*d, 9), std::string("EVENEMENT"));
    CHECK(d->keywordContext.known(0) && !d->keywordContext.known(7));  // photo 7: the keywords alone say nothing
    CHECK(d->folderContext.known(8) && d->folderContext.text(8) == "MISSION");  // the original stays available

    // The other priority: the folder context file first, the keywords fill the gaps.
    rules.keywordsFirst = false;
    const DatasetPtr f = applyContextRules(raw, rules);
    CHECK_EQ(contextOf(*f, 8), std::string("MISSION"));
    CHECK_EQ(contextOf(*f, 0), std::string("Deplacements"));
    CHECK_EQ(contextOf(*f, 9), std::string("EVENEMENT"));

    // Counting by context reads the one that is resolved, like every other calculation.
    const Counts byContext = countBy(*d, selectAll(*d), Dim::Context);
    CHECK_EQ(byContext.known, std::size_t(6));
    CHECK_EQ(byContext.unusable, std::size_t(1));
    CHECK_EQ(byContext.rows[0].label, std::string("Deplacements"));
    CHECK_EQ(byContext.rows[0].count, std::size_t(3));

    // Keywords no rule lists, most used first, each with the context its rule gives.
    rules.keywordsFirst = true;
    const std::vector<KeywordUse> use = keywordUsage(*d, selectAll(*d), rules);
    std::size_t unassociated = 0;
    for (const KeywordUse& k : use)
        if (k.context.empty()) ++unassociated;
    CHECK_EQ(use[0].keyword, std::string("Chat"));  // on photos 3 and 7
    CHECK_EQ(use[0].photos, std::size_t(2));
    CHECK(use[0].context.empty());
    CHECK_EQ(unassociated, std::size_t(2));  // Chat and Jardin
    for (const KeywordUse& k : use) {
        if (k.keyword == "Bordeaux") CHECK(k.context.empty());
        if (k.keyword == "vacances") CHECK_EQ(k.context, std::string("Deplacements"));
    }

    // The quality report says how many photos carry keywords that no rule lists.
    const Quality q = quality(*d, selectAll(*d));
    CHECK(q.keywordRules);
    CHECK_EQ(q.photosWithKeywords, std::size_t(6));   // photos 0, 1, 2, 3, 7, 8
    CHECK_EQ(q.keywordsUnassociated, std::size_t(2));  // 3 and 7
    CHECK_EQ(q.keywordsAmbiguous, std::size_t(1));     // photo 0: Voyage and Architecture are two rules
    CHECK(!quality(*raw, selectAll(*raw)).keywordRules);

    // No rule again: back to the folder contexts.
    const DatasetPtr back = applyContextRules(d, ContextRules{});
    CHECK(!back->keywordRules);
    CHECK_EQ(contextOf(*back, 8), std::string("MISSION"));
    CHECK(applyContextRules(nullptr, rules) == nullptr);
    return 0;
}

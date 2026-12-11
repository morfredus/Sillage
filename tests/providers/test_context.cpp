// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The folder context file: what is required, what is only reported, what makes it invalid.
#include <string>

#include "check.h"
#include "sillage/context.h"

using namespace sillage;

int main() {
    // A complete file.
    {
        const FolderContext c = parseContext(R"({"schema":2,"context":"evenement","subject":" paysage ","motif":"Mariage","description":"","created":"2026-01-01","updated":"2026-02-02"})");
        CHECK_EQ(c.status, std::string("ok"));
        CHECK(c.context && *c.context == "EVENEMENT");          // trimmed, upper case
        CHECK(c.subject && *c.subject == "PAYSAGE");
        CHECK(c.motif && *c.motif == "Mariage");
        CHECK(!c.description);                                   // empty text is none
        CHECK(c.created && *c.created == "2026-01-01" && c.updated && *c.updated == "2026-02-02");
        CHECK(c.warnings.empty());
        CHECK_EQ(c.schema, 2);
    }
    // Outside the vocabulary: kept as written, reported, never converted.
    {
        const FolderContext c = parseContext(R"({"schema":2,"context":"Safari","subject":"Insectes"})");
        CHECK_EQ(c.status, std::string("ok"));
        CHECK(*c.context == "SAFARI" && *c.subject == "INSECTES");
        CHECK(c.warnings.size() == 2 && c.warnings[0] == "context_unknown" && c.warnings[1] == "subject_unknown");
    }
    // A newer schema is read as well as possible.
    {
        const FolderContext c = parseContext(R"({"schema":3,"context":"LIBRE","subject":"GENERAL","future":true})");
        CHECK_EQ(c.status, std::string("ok"));
        CHECK(c.warnings.size() == 1 && c.warnings[0] == "future_schema");
    }
    // An older schema may lack the subject.
    {
        const FolderContext c = parseContext(R"({"schema":1,"context":"LIBRE"})");
        CHECK_EQ(c.status, std::string("ok"));
        CHECK(!c.subject && c.warnings.size() == 1 && c.warnings[0] == "subject_missing");
    }
    // What makes it invalid.
    for (const char* bad : {"not json", "[1,2]", R"({"context":"LIBRE","subject":"GENERAL"})", R"({"schema":"2","context":"LIBRE"})",
                            R"({"schema":2,"subject":"GENERAL"})", R"({"schema":2,"context":"  ","subject":"GENERAL"})",
                            R"({"schema":2,"context":"LIBRE"})", R"({"schema":2,"context":5,"subject":"GENERAL"})"}) {
        const FolderContext c = parseContext(bad);
        CHECK_EQ(c.status, std::string("invalid"));
        CHECK(!c.error.empty());
    }
    CHECK_EQ(knownContexts().size(), 7u);
    CHECK_EQ(knownSubjects().size(), 6u);
    return TEST_RESULT();
}

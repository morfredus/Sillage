// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Turn the keywords photos already carry into contexts ("Trips", "Street"), without touching them.
#include "common.h"
#include "sillage/engine.h"

int main(int argc, char** argv) {
    sillage::Engine engine;
    if (!engine.loadDatasetJson(readFile(argc > 1 ? argv[1] : "data/photos.json")).ok) return 1;

    for (const sillage::KeywordUse& use : engine.keywordUsage({})) std::cout << use.keyword << ": " << use.photos << "\n";

    sillage::ContextRules rules;
    std::string error;
    const std::string text = R"({"version":1,"priority":"keywords","rules":[
        {"context":"Trips","keywords":["travel"]},
        {"context":"Street","keywords":["street"]}]})";
    if (!sillage::contextRulesFromJson(text, rules, &error)) {
        std::cerr << error << "\n";
        return 1;
    }
    engine.setContextRules(rules);  // kept across loads
    print("Contexts", engine.count({}, sillage::Dim::Context));
    return 0;
}

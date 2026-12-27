// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// One business logic, three ways to call it: C++ (Engine::call), the C interface, and the command
// line. The same requests must give the same responses, byte for byte.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "check.h"
#include "testfiles.h"
#include "fixture.h"
#include "sillage.h"
#include "sillage/engine.h"

using namespace sillage::testing;

#ifndef SILLAGE_CLI_PATH
#error "SILLAGE_CLI_PATH is set by CMake"
#endif

int main() {
    // The dataset goes in as a file for the command line; the requests are the same everywhere.
    const std::string dataFile = "three_ways_dataset.json", reqFile = "three_ways_requests.txt", outFile = "three_ways_out.txt";
    std::ofstream(dataFile) << kApiFixture;
    const std::vector<std::string> requests = {
        R"({"v":1,"id":"1","op":"describe"})",
        R"({"v":1,"id":"2","op":"histogram","dim":"camera"})",
        R"({"v":1,"id":"3","op":"histogram","dim":"focal_length","query":{"filters":{"year":{"from":2020},"rejected":["false"]}}})",
        R"({"v":1,"id":"4","op":"matrix","rows":"camera","cols":"year","measure":"average_rating"})",
        R"({"v":1,"id":"5","op":"summary","query":{"excluded_cameras":["Cam B"]}})",
        R"({"v":1,"id":"6","op":"compare","query_a":{"filters":{"year":{"to":2020}}},"query_b":{"filters":{"year":{"from":2021}}}})",
        R"({"v":1,"id":"7","op":"histogram","dim":"nope"})",
        R"({"v":1,"id":"8","op":"quality","query":{"filters":{"year":{"from":2021}}}})",
        R"({"v":1,"id":"9","op":"profile","query":{"excluded_cameras":["Cam B"]}})",
        R"({"v":1,"id":"10","op":"profile_changes","query_a":{"filters":{"year":{"to":2020}}},"query_b":{"filters":{"year":{"from":2021}}}})",
        // Keyword rules: set, then read by the calculations, the keyword list and the quality report.
        R"({"v":1,"id":"11","op":"set_context_rules","rules":{"priority":"keywords","rules":[{"context":"Dogs","keywords":["Dog"]},{"context":"Outings","keywords":["park"]}]}})",
        R"({"v":1,"id":"12","op":"histogram","dim":"context"})",
        R"({"v":1,"id":"13","op":"keyword_usage"})",
        R"({"v":1,"id":"14","op":"quality"})",
        R"({"v":1,"id":"15","op":"context_rules"})",
        R"({"v":1,"id":"16","op":"set_context_rules","rules":{"priority":"both"}})",   // an error must also be identical
        R"({"v":1,"id":"17","op":"profile_by_context"})",
        R"({"v":1,"id":"18","op":"gear"})"};

    // 1. C++.
    sillage::Engine engine;
    CHECK(engine.loadDatasetJson(kApiFixture).ok);
    std::vector<std::string> viaCpp;
    for (const std::string& r : requests) viaCpp.push_back(engine.call(r));

    // 2. C interface.
    sillage_engine* c = sillage_create(nullptr);
    CHECK(c != nullptr);
    const std::string load = std::string(R"({"v":1,"op":"load","dataset":)") + kApiFixture + "}";
    char* loaded = sillage_call(c, load.c_str());
    CHECK(std::string(loaded).find("\"ok\":true") != std::string::npos);
    sillage_free_string(loaded);
    std::vector<std::string> viaC;
    for (const std::string& r : requests) {
        char* out = sillage_call(c, r.c_str());
        viaC.push_back(out);
        sillage_free_string(out);
    }
    sillage_destroy(c);

    // 3. Command line: the same requests, one per line, through `serve --stdio`.
    {
        std::ofstream in(reqFile);
        for (const std::string& r : requests) in << r << "\n";
    }
    std::string cmd = std::string("\"") + SILLAGE_CLI_PATH + "\" serve --stdio --dataset \"" + dataFile + "\" < \"" + reqFile + "\" > \"" + outFile + "\"";
#ifdef _WIN32
    cmd = "\"" + cmd + "\"";  // cmd.exe strips one pair of outer quotes
#endif
    CHECK_EQ(std::system(cmd.c_str()), 0);
    std::vector<std::string> viaCli;
    {
        std::istringstream lines(slurp(outFile));
        std::string line;
        while (std::getline(lines, line)) viaCli.push_back(line);
    }

    CHECK_EQ(viaCpp.size(), requests.size());
    CHECK_EQ(viaC.size(), requests.size());
    CHECK_EQ(viaCli.size(), requests.size());
    for (std::size_t i = 0; i < requests.size() && i < viaCli.size(); ++i) {
        CHECK_EQ(viaC[i], viaCpp[i]);
        CHECK_EQ(viaCli[i], viaCpp[i]);
    }
    // The rules can also come from a file, with the command line's own option.
    {
        const std::string rulesFile = "three_ways_rules.json";
        std::ofstream(rulesFile) << R"({"rules":[{"context":"Dogs","keywords":["dog"]}]})";
        std::string byFile = std::string("\"") + SILLAGE_CLI_PATH + "\" histogram --dataset \"" + dataFile + "\" --dim context --context-rules \"" + rulesFile + "\" > \"" + outFile + "\"";
#ifdef _WIN32
        byFile = "\"" + byFile + "\"";
#endif
        CHECK_EQ(std::system(byFile.c_str()), 0);
        CHECK(slurp(outFile).find("Dogs") != std::string::npos);
        std::remove(rulesFile.c_str());
    }
    std::remove(dataFile.c_str());
    std::remove(reqFile.c_str());
    std::remove(outFile.c_str());
    return TEST_RESULT();
}

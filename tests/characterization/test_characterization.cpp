// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Non-regression test: the engine must give the same numbers as the Photo page of morfAnalytics.
//
// golden.json holds what the ORIGINAL page code computed on synthetic-dataset.json (made by
// tools/oracle/run-oracle.js). This test runs the same questions from cases.json through the
// engine and compares everything: counts, histograms, 63 cross tabulations, 4 group summaries.
// No JavaScript runs here, and no real data is involved.
#include <cmath>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "check.h"
#include "testfiles.h"
#include "sillage/analysis.h"
#include "sillage/json_dataset.h"

using namespace sillage::testing;

using json = nlohmann::json;
using namespace sillage;

namespace {

// Deep comparison. Numbers match within a relative 1e-9 (medians and means are computed in a
// different order than the page); everything else must be identical. Returns the first difference.
std::string firstDifference(const json& expected, const json& actual, const std::string& where) {
    if (expected.is_number() && actual.is_number()) {
        const double a = expected.get<double>(), b = actual.get<double>();
        if (std::fabs(a - b) <= 1e-9 * std::max(1.0, std::fabs(a))) return {};
        return where + ": expected " + expected.dump() + ", got " + actual.dump();
    }
    if (expected.type() != actual.type()) {
        return where + ": expected " + expected.dump() + ", got " + actual.dump();
    }
    if (expected.is_object()) {
        for (const auto& [k, v] : expected.items()) {
            if (!actual.contains(k)) return where + "/" + k + ": missing in the engine result";
            const std::string d = firstDifference(v, actual.at(k), where + "/" + k);
            if (!d.empty()) return d;
        }
        for (const auto& [k, v] : actual.items()) {
            if (!expected.contains(k)) return where + "/" + k + ": unexpected in the engine result";
        }
        return {};
    }
    if (expected.is_array()) {
        if (expected.size() != actual.size()) {
            return where + ": expected " + std::to_string(expected.size()) + " items, got " +
                   std::to_string(actual.size());
        }
        for (std::size_t i = 0; i < expected.size(); ++i) {
            const std::string d = firstDifference(expected[i], actual[i], where + "[" + std::to_string(i) + "]");
            if (!d.empty()) return d;
        }
        return {};
    }
    return expected == actual ? std::string() : where + ": expected " + expected.dump() + ", got " + actual.dump();
}

const std::map<std::string, Dim>& categoricalDims() {
    static const std::map<std::string, Dim> m = {
        {"cam", Dim::Camera}, {"lens", Dim::Lens}, {"type", Dim::FileType}, {"folder", Dim::Folder},
        {"ctx", Dim::Context}, {"subj", Dim::Subject}, {"year", Dim::Year}, {"month", Dim::Month},
        {"rate", Dim::Rating}, {"rej", Dim::Rejected}, {"pick", Dim::Picked}, {"edit", Dim::Edited},
        {"src", Dim::Source}, {"lbl", Dim::ColorLabel}, {"kw", Dim::Keyword}};
    return m;
}
const std::map<std::string, NumDim>& numericDims() {
    static const std::map<std::string, NumDim> m = {{"focal", NumDim::FocalLength},
        {"aperture", NumDim::Aperture}, {"iso", NumDim::Iso}, {"shutter", NumDim::ShutterSpeed}};
    return m;
}

Filter filterOf(const json& sc) {
    Filter f;
    if (sc.contains("cat")) {
        for (const auto& [k, v] : sc["cat"].items())
            f.categories[categoricalDims().at(k)] = v.get<std::vector<std::string>>();
    }
    if (sc.contains("ranges")) {
        for (const auto& [k, v] : sc["ranges"].items())
            for (const auto& r : v)
                f.ranges[numericDims().at(k)].push_back({r[0].get<double>(), r[1].get<double>(), r[2].get<std::string>()});
    }
    if (sc.contains("from")) f.yearFrom = sc["from"].get<int>();
    if (sc.contains("to")) f.yearTo = sc["to"].get<int>();
    if (sc.contains("excl")) f.excludedCameras = sc["excl"].get<std::vector<std::string>>();
    if (sc.contains("owned")) f.ownedCameras = sc["owned"].get<std::vector<std::string>>();
    if (sc.contains("lens")) f.categories[Dim::Lens] = {sc["lens"].get<std::string>()};
    return f;
}

json rowsOf(const Counts& c) {
    json rows = json::object();
    for (const auto& r : c.rows) rows[r.label] = r.count;
    return {{"known", c.known}, {"rows", rows}};
}

json statJson(const Stat& s) { return s.value ? json(*s.value) : json(nullptr); }

json topJson(const std::vector<CountRow>& v) {
    json a = json::array();
    for (const auto& x : v) a.push_back({x.label, x.count});
    return a;
}

// The reference was recorded with these focal buckets; the engine's own have changed since. Empty: the engine's defaults.
std::vector<Range> focalBuckets;
std::vector<Range> bucketsOf(NumDim dim) { return dim == NumDim::FocalLength ? focalBuckets : std::vector<Range>{}; }

Axis axisOf(const std::string& k) {
    if (numericDims().count(k)) return Axis::buckets(numericDims().at(k), bucketsOf(numericDims().at(k)));
    return Axis::category(categoricalDims().at(k));
}

Measure measureOf(const std::string& k) {
    static const std::map<std::string, Measure> m = {{"count", Measure::Count},
        {"medfocal", Measure::MedianFocalLength}, {"medaperture", Measure::MedianAperture},
        {"mediso", Measure::MedianIso}, {"medshutter", Measure::MedianShutterSpeed},
        {"avgrate", Measure::AverageRating}, {"edrate", Measure::EditedRate}};
    return m.at(k);
}

}  // namespace

int main() {
    const std::string dir = SILLAGE_CHARACTERIZATION_DIR;
    const ImportResult imported = importDatasetJson(slurp(dir + "/synthetic-dataset.json"));
    CHECK(imported.dataset != nullptr);
    if (!imported.dataset) return 1;
    CHECK(imported.error.empty());
    CHECK(imported.warnings.empty());  // a clean file: nothing unusable, nothing ignored
    const Dataset& d = *imported.dataset;
    const json cases = json::parse(slurp(dir + "/cases.json"));
    const json golden = json::parse(slurp(dir + "/golden.json"));

    for (const auto& r : cases["focal_buckets"]) focalBuckets.push_back({r[0].get<double>(), r[1].get<double>(), r[2].get<std::string>()});

    // Filters, counts and histograms.
    for (const auto& sc : cases["scenarios"]) {
        const std::string name = sc["name"].get<std::string>();
        const Selection sel = select(d, filterOf(sc));
        json got = {{"selected", sel.size()}, {"cat", json::object()}, {"hist", json::object()}};
        for (const auto& [k, dim] : categoricalDims()) got["cat"][k] = rowsOf(countBy(d, sel, dim));
        for (const auto& [k, dim] : numericDims()) got["hist"][k] = rowsOf(histogram(d, sel, dim, bucketsOf(dim)));
        const std::string diff = firstDifference(golden["scenarios"][name], got, "scenario " + name);
        if (!diff.empty()) std::cerr << diff << "\n";
        CHECK(diff.empty());
    }

    // Cross tabulations: every pair of axes with every measure.
    const Selection all = selectAll(d);
    for (const auto& [key, expected] : golden["matrix"].items()) {
        const std::size_t a = key.find('|'), b = key.rfind('|');
        const Matrix m = crossTab(d, all, axisOf(key.substr(0, a)), axisOf(key.substr(a + 1, b - a - 1)),
                                  measureOf(key.substr(b + 1)));
        json cells = json::object();
        for (std::size_t i = 0; i < m.rowLabels.size(); ++i) {
            for (std::size_t j = 0; j < m.colLabels.size(); ++j) {
                const Cell& c = m.cells[i * m.colLabels.size() + j];
                if (c.photos == 0) continue;
                cells[m.rowLabels[i] + "\x01" + m.colLabels[j]] = {{"n", c.photos}, {"v", statJson(c.stat)}};
            }
        }
        const json got = {{"classified", m.classified}, {"rows", m.rowLabels.size()},
                          {"cols", m.colLabels.size()}, {"cells", cells}};
        const std::string diff = firstDifference(expected, got, "matrix " + key);
        if (!diff.empty()) std::cerr << diff << "\n";
        CHECK(diff.empty());
    }

    // Group summaries.
    for (const auto& [name, g] : cases["groups"].items()) {
        const Summary s = summarize(d, select(d, filterOf(g)));
        const json got = {{"n", s.photos}, {"mf", statJson(s.focalLength)}, {"ma", statJson(s.aperture)},
            {"mi", statJson(s.iso)}, {"ms", statJson(s.shutterSpeed)}, {"avg", statJson(s.rating)},
            {"rated", s.rating.known}, {"ed", statJson(s.edited)}, {"edK", s.edited.known},
            {"rej", statJson(s.rejected)}, {"rejK", s.rejected.known}, {"pick", statJson(s.picked)},
            {"pickK", s.picked.known}, {"kw", statJson(s.keyword)}, {"kwK", s.keyword.known},
            {"tf", topJson(s.topFocalLengths)}, {"tl", topJson(s.topLenses)}, {"tk", topJson(s.topKeywords)}};
        // The top lists are checked rank by rank: the counts must match, and each label must really
        // have that count. Two labels with the same count may come in either order.
        json expected = golden["summary"][name];
        json gotRest = got;
        for (const char* top : {"tf", "tl", "tk"}) {
            const json& want = expected[top];
            const json& have = got[top];
            const json& counts = expected[std::string(top) + "All"];
            CHECK_EQ(want.size(), have.size());
            for (std::size_t i = 0; i < std::min(want.size(), have.size()); ++i) {
                CHECK_EQ(want[i][1].get<int>(), have[i][1].get<int>());
                const std::string label = have[i][0].get<std::string>();
                CHECK(counts.contains(label) && counts[label] == have[i][1]);
            }
            expected.erase(top);
            expected.erase(std::string(top) + "All");
            gotRest.erase(top);
        }
        const std::string diff = firstDifference(expected, gotRest, "summary " + name);
        if (!diff.empty()) std::cerr << diff << "\n";
        CHECK(diff.empty());
    }
    return TEST_RESULT();
}

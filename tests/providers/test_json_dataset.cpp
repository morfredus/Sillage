// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include <algorithm>
#include <string>

#include "check.h"
#include "sillage/datetime.h"
#include "sillage/json_dataset.h"

using sillage::State;

static bool hasWarning(const sillage::ImportResult& r, const std::string& part) {
    return std::any_of(r.warnings.begin(), r.warnings.end(),
                       [&](const std::string& w) { return w.find(part) != std::string::npos; });
}

static bool refused(const char* json, const char* errorPart) {
    const sillage::ImportResult r = sillage::importDatasetJson(json);
    const bool ok = r.dataset == nullptr && r.error.find(errorPart) != std::string::npos;
    if (!ok) {
        std::cerr << "expected an error containing '" << errorPart << "' for: " << json
                  << "\n  got error: '" << r.error << "'\n";
        ++sillage_test::failures();
    }
    return ok;
}

// Five rows built to cover every state of every kind of column. Synthetic: no real data.
static const char* const kFixture = R"({
  "count": 5,
  "dictionaries": {
    "camera": ["Cam A", "Cam B"], "lens": ["Lens 1"],
    "keyword": ["alpha", "beta"], "color_label": ["red"]
  },
  "columns": {
    "taken_at":     ["2016-08-11 13:31:04", null, "not a date", "2020-02-29 08:00:00", "2021-01-01 00:00:00"],
    "camera":       [0, 1, 7, null, "oops"],
    "lens":         [0, 0, 0, 0, 0],
    "focal_length": [300, 24.5, "x", null, 50],
    "rating":       [0, 4, 4.0, null, 4.5],
    "rejected":     [false, true, null, 1, false],
    "fingerprint":  ["6cdc9b9f17e60c2d", "zz", null, "ff", "FF"],
    "keywords":     [[0, 1], [], null, [0, 9], "bad"],
    "color_labels": [[], [0], null, null, null],
    "mystery":      [1, 2, 3, 4, 5]
  },
  "folders": { "1": "2016", "x": "bad", "2": 5 }
})";

int main() {
    const sillage::ImportResult r = sillage::importDatasetJson(kFixture);
    CHECK(r.error.empty());
    CHECK(r.dataset != nullptr);
    if (r.dataset == nullptr) {
        return 1;
    }
    const sillage::Dataset& d = *r.dataset;
    CHECK_EQ(d.rows(), 5u);

    // Dates: known, absent (null), unusable (not a date).
    CHECK(d.takenAt.known(0));
    const std::int64_t expectedShot = sillage::parseLocalDateTime("2016-08-11 13:31:04").value_or(-1);
    CHECK_EQ(d.takenAt.value(0), expectedShot);
    CHECK(d.takenAt.state(1) == State::Absent);
    CHECK(d.takenAt.state(2) == State::Unusable);
    CHECK(d.takenAt.known(3));

    // Dictionary text: a code out of range and a string where a code belongs are unusable.
    CHECK_EQ(d.camera.text(0), std::string("Cam A"));
    CHECK_EQ(d.camera.text(1), std::string("Cam B"));
    CHECK(d.camera.state(2) == State::Unusable);
    CHECK(d.camera.state(3) == State::Absent);
    CHECK(d.camera.state(4) == State::Unusable);
    CHECK_EQ(d.lens.count(State::Known), 5u);

    // Numbers.
    CHECK_EQ(d.focalLength.value(0), 300.0);
    CHECK_EQ(d.focalLength.value(1), 24.5);
    CHECK(d.focalLength.state(2) == State::Unusable);
    CHECK(d.focalLength.state(3) == State::Absent);

    // Integers: 4.0 is accepted, 4.5 is not.
    CHECK(d.rating.state(0) == State::Absent);  // 0 is "not rated": no rating, never a rating of zero
    CHECK_EQ(d.rating.value(1), 4);
    CHECK_EQ(d.rating.value(2), 4);
    CHECK(d.rating.state(3) == State::Absent);
    CHECK(d.rating.state(4) == State::Unusable);

    // Booleans: only true and false; a number is unusable.
    CHECK(d.rejected.known(0) && !d.rejected.value(0));
    CHECK(d.rejected.known(1) && d.rejected.value(1));
    CHECK(d.rejected.state(2) == State::Absent);
    CHECK(d.rejected.state(3) == State::Unusable);

    // Fingerprints: hexadecimal, either case.
    CHECK_EQ(d.fingerprint.value(0), 0x6cdc9b9f17e60c2dULL);
    CHECK(d.fingerprint.state(1) == State::Unusable);
    CHECK(d.fingerprint.state(2) == State::Absent);
    CHECK_EQ(d.fingerprint.value(3), 255ULL);
    CHECK_EQ(d.fingerprint.value(4), 255ULL);

    // Lists: one bad element, or a non-list, makes the whole value unusable.
    CHECK(d.keywords.known(0));
    CHECK_EQ(d.keywords.codes(0).size(), 2u);
    CHECK(d.keywords.known(1));
    CHECK(d.keywords.codes(1).empty());
    CHECK(d.keywords.state(2) == State::Absent);
    CHECK(d.keywords.state(3) == State::Unusable);
    CHECK(d.keywords.state(4) == State::Unusable);
    CHECK(d.colorLabels.known(0) && d.colorLabels.codes(0).empty());
    CHECK(d.colorLabels.known(1) && d.colorLabels.codes(1).size() == 1u);

    // A column that is not in the document is absent for every row.
    CHECK_EQ(d.aperture.count(State::Absent), 5u);
    CHECK_EQ(d.latitude.count(State::Absent), 5u);

    // Nothing is skipped silently.
    CHECK(hasWarning(r, "ignored column \"mystery\""));
    CHECK(hasWarning(r, "ignored folder entry \"x\""));
    CHECK(hasWarning(r, "ignored folder entry \"2\""));
    CHECK_EQ(d.folderLabels.size(), 1u);
    CHECK_EQ(d.folderLabels.at(1), std::string("2016"));

    // Structural problems refuse the whole document.
    refused("not json", "not valid JSON");
    refused("[1,2,3]", "must be a JSON object");
    refused("{}", "missing \"columns\"");
    refused(R"({"columns": []})", "missing \"columns\"");
    refused(R"({"count": -1, "columns": {}})", "non-negative integer");
    refused(R"({"count": 3, "columns": {"iso": [100, 200]}})", "\"iso\" has 2 entries, expected 3");
    // Columns are read in alphabetical order, so the first one sets the length the others must match.
    refused(R"({"columns": {"iso": [100, 200], "aperture": [2.8]}})", "entries, expected 1");
    refused(R"({"columns": {"iso": 100}})", "\"iso\" is not an array");

    // Edge cases that are valid.
    const sillage::ImportResult empty = sillage::importDatasetJson(R"({"count": 0, "columns": {}})");
    CHECK(empty.dataset != nullptr && empty.dataset->rows() == 0u);
    const sillage::ImportResult noColumn = sillage::importDatasetJson(R"({"count": 2, "columns": {}})");
    CHECK(noColumn.dataset != nullptr && noColumn.dataset->rows() == 2u);
    CHECK(noColumn.dataset != nullptr && noColumn.dataset->takenAt.count(State::Absent) == 2u);

    // Without dictionaries, a coded value cannot be decoded: unusable, with a warning.
    const sillage::ImportResult noDict =
        sillage::importDatasetJson(R"({"dictionaries": 3, "columns": {"camera": [0, null]}})");
    CHECK(noDict.dataset != nullptr);
    CHECK(hasWarning(noDict, "dictionaries"));
    CHECK(noDict.dataset != nullptr && noDict.dataset->camera.state(0) == State::Unusable);
    CHECK(noDict.dataset != nullptr && noDict.dataset->camera.state(1) == State::Absent);
    return TEST_RESULT();
}

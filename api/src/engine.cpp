// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "sillage/engine.h"

#include <algorithm>

#include "sillage/json_dataset.h"
#include "sillage/text.h"

namespace sillage {

namespace {
const Dataset& emptyDataset() {
    static const Dataset none;
    return none;
}
}  // namespace

void Engine::load(DatasetPtr data) { data_ = std::move(data); }

LoadReport Engine::loadDatasetJson(std::string_view text) {
    LoadReport report;
    ImportResult r = importDatasetJson(text);
    report.warnings = std::move(r.warnings);
    if (!r.dataset) {
        report.error = r.error;  // the previous dataset stays in place
        return report;
    }
    report.ok = true;
    report.rows = r.dataset->rows();
    data_ = std::move(r.dataset);
    return report;
}

Counts Engine::count(const Filter& f, Dim dim) const {
    const Dataset& d = data_ ? *data_ : emptyDataset();
    return countBy(d, select(d, f), dim);
}

Counts Engine::histogram(const Filter& f, NumDim dim, const std::vector<Range>& ranges) const {
    const Dataset& d = data_ ? *data_ : emptyDataset();
    return sillage::histogram(d, select(d, f), dim, ranges);
}

Matrix Engine::matrix(const Filter& f, const Axis& rows, const Axis& cols, Measure what) const {
    const Dataset& d = data_ ? *data_ : emptyDataset();
    return crossTab(d, select(d, f), rows, cols, what);
}

Summary Engine::summary(const Filter& f) const {
    const Dataset& d = data_ ? *data_ : emptyDataset();
    return summarize(d, select(d, f));
}

Quality Engine::quality(const Filter& f) const {
    const Dataset& d = data_ ? *data_ : emptyDataset();
    return sillage::quality(d, select(d, f));
}

Profile Engine::profile(const Filter& f) const {
    const Dataset& d = data_ ? *data_ : emptyDataset();
    return sillage::profile(d, select(d, f));
}

std::vector<int> Engine::years() const {
    std::vector<int> out;
    for (const CountRow& r : count(Filter{}, Dim::Year).rows)
        if (const auto year = text::toInt(r.label)) out.push_back(*year);
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<ProfileChange> Engine::profileChanges(const Filter& before, const Filter& after) const {
    return compareProfiles(profile(before), profile(after));
}

}  // namespace sillage

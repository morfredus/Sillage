// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "sillage/analysis.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <set>
#include <unordered_map>

namespace sillage {

namespace {

// Reading access to one dimension of a dataset, whatever the column behind it.
class DimView {
public:
    DimView(const Dataset& d, Dim dim) : d_(d), dim_(dim) {}

    bool multi() const { return dim_ == Dim::ColorLabel || dim_ == Dim::Keyword; }

    State state(std::size_t i) const {
        switch (dim_) {
            case Dim::Camera: return d_.camera.state(i);
            case Dim::Lens: return d_.lens.state(i);
            case Dim::FileType: return d_.fileType.state(i);
            case Dim::Folder: return d_.folderId.state(i);
            case Dim::Context: return d_.context.state(i);
            case Dim::Subject: return d_.subject.state(i);
            case Dim::Year: return d_.year.state(i);
            case Dim::Month: return d_.month.state(i);
            case Dim::Rating: return d_.rating.state(i);
            case Dim::Rejected: return d_.rejected.state(i);
            case Dim::Picked: return d_.picked.state(i);
            case Dim::Edited: return d_.editedAny.state(i);
            case Dim::Source: return d_.source.state(i);
            case Dim::ColorLabel: return d_.colorLabels.state(i);
            case Dim::Keyword: return d_.keywords.state(i);
        }
        return State::Absent;
    }

    // The key of a single-valued dimension at row i (meaningful only when the state is Known):
    // a dictionary code, or the number itself.
    std::int64_t key(std::size_t i) const {
        switch (dim_) {
            case Dim::Camera: return d_.camera.code(i);
            case Dim::Lens: return d_.lens.code(i);
            case Dim::FileType: return d_.fileType.code(i);
            case Dim::Folder: return d_.folderId.value(i);
            case Dim::Context: return d_.context.code(i);
            case Dim::Subject: return d_.subject.code(i);
            case Dim::Year: return d_.year.value(i);
            case Dim::Month: return d_.month.value(i);
            case Dim::Rating: return d_.rating.value(i);
            case Dim::Rejected: return d_.rejected.value(i) ? 1 : 0;
            case Dim::Picked: return d_.picked.value(i) ? 1 : 0;
            case Dim::Edited: return d_.editedAny.value(i) ? 1 : 0;
            case Dim::Source: return d_.source.code(i);
            default: return 0;
        }
    }

    // The keys of a multi-valued dimension at row i (empty unless Known).
    const std::vector<int>& keys(std::size_t i) const {
        return dim_ == Dim::ColorLabel ? d_.colorLabels.codes(i) : d_.keywords.codes(i);
    }

    std::string label(std::int64_t k) const {
        switch (dim_) {
            case Dim::Camera: return dictLabel(d_.camera.dictionary(), k);
            case Dim::Lens: return dictLabel(d_.lens.dictionary(), k);
            case Dim::FileType: return dictLabel(d_.fileType.dictionary(), k);
            case Dim::Context: return dictLabel(d_.context.dictionary(), k);
            case Dim::Subject: return dictLabel(d_.subject.dictionary(), k);
            case Dim::Source: return dictLabel(d_.source.dictionary(), k);
            case Dim::ColorLabel: return dictLabel(d_.colorLabels.dictionary(), k);
            case Dim::Keyword: return dictLabel(d_.keywords.dictionary(), k);
            case Dim::Folder: {
                const auto it = d_.folderLabels.find(static_cast<std::int32_t>(k));
                return it != d_.folderLabels.end() ? it->second : "#" + std::to_string(k);
            }
            case Dim::Rejected:
            case Dim::Picked:
            case Dim::Edited: return k != 0 ? "true" : "false";
            default: return std::to_string(k);  // Year, Month, Rating
        }
    }

    // The keys a label stands for (several folders can share a label, none if it is unknown).
    std::vector<std::int64_t> keysForLabel(const std::string& text) const {
        std::vector<std::int64_t> out;
        switch (dim_) {
            case Dim::Camera: dictKeys(d_.camera.dictionary(), text, out); break;
            case Dim::Lens: dictKeys(d_.lens.dictionary(), text, out); break;
            case Dim::FileType: dictKeys(d_.fileType.dictionary(), text, out); break;
            case Dim::Context: dictKeys(d_.context.dictionary(), text, out); break;
            case Dim::Subject: dictKeys(d_.subject.dictionary(), text, out); break;
            case Dim::Source: dictKeys(d_.source.dictionary(), text, out); break;
            case Dim::ColorLabel: dictKeys(d_.colorLabels.dictionary(), text, out); break;
            case Dim::Keyword: dictKeys(d_.keywords.dictionary(), text, out); break;
            case Dim::Folder:
                for (const auto& entry : d_.folderLabels) {
                    if (entry.second == text) {
                        out.push_back(entry.first);
                    }
                }
                if (text.size() > 1 && text[0] == '#') {  // a folder without label is named "#<id>"
                    const std::int64_t id = std::atoll(text.c_str() + 1);
                    if (std::to_string(id) == text.substr(1) && d_.folderLabels.count(static_cast<std::int32_t>(id)) == 0) {
                        out.push_back(id);
                    }
                }
                break;
            case Dim::Rejected:
            case Dim::Picked:
            case Dim::Edited:
                if (text == "true") out.push_back(1);
                if (text == "false") out.push_back(0);
                break;
            default: {  // Year, Month, Rating: decimal digits
                char* end = nullptr;
                const long long n = std::strtoll(text.c_str(), &end, 10);
                if (!text.empty() && end != nullptr && *end == '\0') {
                    out.push_back(n);
                }
            }
        }
        return out;
    }

private:
    static std::string dictLabel(const std::vector<std::string>& dict, std::int64_t k) {
        return k >= 0 && static_cast<std::size_t>(k) < dict.size() ? dict[static_cast<std::size_t>(k)]
                                                                   : "#" + std::to_string(k);
    }
    static void dictKeys(const std::vector<std::string>& dict, const std::string& text,
                         std::vector<std::int64_t>& out) {
        for (std::size_t i = 0; i < dict.size(); ++i) {
            if (dict[i] == text) {
                out.push_back(static_cast<std::int64_t>(i));
            }
        }
    }

    const Dataset& d_;
    Dim dim_;
};

const Column<double>& column(const Dataset& d, NumDim dim) {
    switch (dim) {
        case NumDim::FocalLength: return d.focalLength;
        case NumDim::Aperture: return d.aperture;
        case NumDim::Iso: return d.iso;
        case NumDim::ShutterSpeed: return d.shutterSpeedS;
    }
    return d.focalLength;
}

bool inAnyRange(double v, const std::vector<Range>& ranges) {
    return std::any_of(ranges.begin(), ranges.end(),
                       [v](const Range& r) { return v >= r.min && v <= r.max; });
}

// A camera name list turned into dictionary codes of this dataset.
std::set<std::int64_t> cameraCodes(const Dataset& d, const std::vector<std::string>& names) {
    std::set<std::int64_t> codes;
    const DimView cameras(d, Dim::Camera);
    for (const std::string& n : names) {
        for (const std::int64_t k : cameras.keysForLabel(n)) {
            codes.insert(k);
        }
    }
    return codes;
}

constexpr double kNoLimit = 1e9;

std::vector<Range> buildDefaultRanges(NumDim dim) {
    switch (dim) {
        case NumDim::FocalLength:
            return {{14, 15, "14 mm"},    {15.5, 17, "16 mm"},   {17.5, 19, "18 mm"},
                    {19, 22, "20 mm"},    {23, 25, "24 mm"},     {26, 30, "28 mm"},
                    {33, 37, "35 mm"},    {38, 42, "40 mm"},     {47, 53, "50 mm"},
                    {58, 62, "60 mm"},    {66, 72, "70 mm"},     {83, 90, "85 mm"},
                    {98, 105, "100 mm"},  {130, 140, "135 mm"},  {195, 210, "200 mm"},
                    {290, 310, "300 mm"}};
        case NumDim::Aperture:
            return {{0, 1.9, "< f/2"},     {1.9, 2.9, "f/2-2.8"},   {2.9, 4.1, "f/2.8-4"},
                    {4.1, 5.7, "f/4-5.6"}, {5.7, 8.1, "f/5.6-8"},   {8.1, 11.1, "f/8-11"},
                    {11.1, 16.1, "f/11-16"}, {16.1, kNoLimit, "> f/16"}};
        case NumDim::Iso:
            return {{0, 100, "≤100"},      {101, 200, "125-200"},     {201, 400, "250-400"},
                    {401, 800, "500-800"},      {801, 1600, "1000-1600"},  {1601, 3200, "2000-3200"},
                    {3201, 6400, "4000-6400"},  {6401, kNoLimit, "≥8000"}};
        case NumDim::ShutterSpeed:
            return {{0, 0.001, "≤1/1000"},      {0.001, 0.004, "1/1000-1/250"},
                    {0.004, 0.008, "1/250-1/125"},   {0.008, 0.0167, "1/125-1/60"},
                    {0.0167, 0.033, "1/60-1/30"},    {0.033, 0.125, "1/30-1/8"},
                    {0.125, 1, "1/8-1s"},            {1, kNoLimit, "> 1s"}};
    }
    return {};
}

}  // namespace

const std::vector<Range>& defaultRanges(NumDim dim) {
    static const std::vector<Range> focal = buildDefaultRanges(NumDim::FocalLength);
    static const std::vector<Range> aperture = buildDefaultRanges(NumDim::Aperture);
    static const std::vector<Range> iso = buildDefaultRanges(NumDim::Iso);
    static const std::vector<Range> shutter = buildDefaultRanges(NumDim::ShutterSpeed);
    switch (dim) {
        case NumDim::FocalLength: return focal;
        case NumDim::Aperture: return aperture;
        case NumDim::Iso: return iso;
        case NumDim::ShutterSpeed: return shutter;
    }
    return focal;
}

Selection selectAll(const Dataset& data) {
    Selection all(data.rows());
    for (std::size_t i = 0; i < all.size(); ++i) {
        all[i] = static_cast<std::uint32_t>(i);
    }
    return all;
}

Selection select(const Dataset& data, const Filter& filter) {
    // Everything that depends only on the filter is resolved once, before walking the rows.
    struct CategoryTest {
        DimView view;
        std::set<std::int64_t> keys;
    };
    std::vector<CategoryTest> categoryTests;
    for (const auto& entry : filter.categories) {
        if (entry.second.empty()) {
            continue;  // no choice made in this dimension: no filter
        }
        CategoryTest t{DimView(data, entry.first), {}};
        for (const std::string& label : entry.second) {
            for (const std::int64_t k : t.view.keysForLabel(label)) {
                t.keys.insert(k);
            }
        }
        categoryTests.push_back(std::move(t));  // possibly with no key: then nothing passes
    }
    std::vector<std::pair<const Column<double>*, const std::vector<Range>*>> rangeTests;
    for (const auto& entry : filter.ranges) {
        if (!entry.second.empty()) {
            rangeTests.emplace_back(&column(data, entry.first), &entry.second);
        }
    }
    const std::set<std::int64_t> excluded = cameraCodes(data, filter.excludedCameras);
    const std::set<std::int64_t> owned = cameraCodes(data, filter.ownedCameras);
    const bool hasOwned = !filter.ownedCameras.empty();
    const bool hasPeriod = filter.yearFrom.has_value() || filter.yearTo.has_value();

    Selection out;
    for (std::size_t i = 0; i < data.rows(); ++i) {
        bool pass = true;
        for (const CategoryTest& t : categoryTests) {
            if (t.view.state(i) != State::Known) {
                pass = false;
            } else if (t.view.multi()) {
                const std::vector<int>& keys = t.view.keys(i);
                pass = std::any_of(keys.begin(), keys.end(), [&t](int k) { return t.keys.count(k) != 0; });
            } else {
                pass = t.keys.count(t.view.key(i)) != 0;
            }
            if (!pass) {
                break;
            }
        }
        if (pass && data.camera.known(i)) {
            const std::int64_t camera = data.camera.code(i);
            if (excluded.count(camera) != 0 || (hasOwned && owned.count(camera) == 0)) {
                pass = false;
            }
        }
        for (std::size_t r = 0; pass && r < rangeTests.size(); ++r) {
            const Column<double>& col = *rangeTests[r].first;
            pass = col.known(i) && inAnyRange(col.value(i), *rangeTests[r].second);
        }
        if (pass && hasPeriod) {
            pass = data.year.known(i);
            if (pass && filter.yearFrom && data.year.value(i) < *filter.yearFrom) pass = false;
            if (pass && filter.yearTo && data.year.value(i) > *filter.yearTo) pass = false;
        }
        if (pass) {
            out.push_back(static_cast<std::uint32_t>(i));
        }
    }
    return out;
}

Counts countBy(const Dataset& data, const Selection& selection, Dim dim) {
    const DimView view(data, dim);
    Counts result;
    result.total = selection.size();
    std::unordered_map<std::int64_t, std::size_t> perKey;
    for (const std::uint32_t i : selection) {
        const State s = view.state(i);
        if (s == State::Absent) {
            ++result.absent;
        } else if (s == State::Unusable) {
            ++result.unusable;
        } else {
            ++result.known;
            if (view.multi()) {  // once per value; an empty list is known and adds nothing
                for (const int k : view.keys(i)) {
                    ++perKey[k];
                }
            } else {
                ++perKey[view.key(i)];
            }
        }
    }
    result.rows.reserve(perKey.size());
    for (const auto& entry : perKey) {
        result.rows.push_back({view.label(entry.first), entry.second, std::nullopt});
    }
    std::sort(result.rows.begin(), result.rows.end(), [](const CountRow& a, const CountRow& b) {
        return a.count != b.count ? a.count > b.count : a.label < b.label;
    });
    return result;
}

Counts histogram(const Dataset& data, const Selection& selection, NumDim dim,
                 const std::vector<Range>& ranges) {
    const std::vector<Range>& buckets = ranges.empty() ? defaultRanges(dim) : ranges;
    const Column<double>& col = column(data, dim);
    Counts result;
    result.total = selection.size();
    std::vector<std::size_t> perBucket(buckets.size(), 0);
    for (const std::uint32_t i : selection) {
        const State s = col.state(i);
        if (s == State::Absent) {
            ++result.absent;
        } else if (s == State::Unusable) {
            ++result.unusable;
        } else {
            ++result.known;
            const double v = col.value(i);
            for (std::size_t b = 0; b < buckets.size(); ++b) {
                if (v >= buckets[b].min && v <= buckets[b].max) {
                    ++perBucket[b];
                    break;
                }
            }
        }
    }
    for (std::size_t b = 0; b < buckets.size(); ++b) {
        if (perBucket[b] > 0) {
            result.rows.push_back({buckets[b].label, perBucket[b], buckets[b]});
        }
    }
    return result;
}

// Measures

namespace {

double medianOf(std::vector<double>& v) {
    std::sort(v.begin(), v.end());
    const std::size_t m = v.size() / 2;
    return v.size() % 2 != 0 ? v[m] : (v[m - 1] + v[m]) / 2.0;
}

Stat medianStat(const Column<double>& col, const Selection& sel) {
    Stat out;
    out.total = sel.size();
    std::vector<double> values;
    for (const std::uint32_t i : sel) {
        if (col.known(i)) {
            values.push_back(col.value(i));
        }
    }
    out.known = values.size();
    if (!values.empty()) {
        out.value = medianOf(values);
    }
    return out;
}

Stat rateStat(const Column<bool>& col, const Selection& sel) {
    Stat out;
    out.total = sel.size();
    std::size_t yes = 0;
    for (const std::uint32_t i : sel) {
        if (col.known(i)) {
            ++out.known;
            yes += col.value(i) ? 1 : 0;
        }
    }
    if (out.known > 0) {
        out.value = static_cast<double>(yes) / static_cast<double>(out.known);
    }
    return out;
}

}  // namespace

Stat measure(const Dataset& data, const Selection& sel, Measure what) {
    switch (what) {
        case Measure::Count: {
            Stat s;
            s.total = s.known = sel.size();
            s.value = static_cast<double>(sel.size());
            return s;
        }
        case Measure::MedianFocalLength: return medianStat(data.focalLength, sel);
        case Measure::MedianAperture: return medianStat(data.aperture, sel);
        case Measure::MedianIso: return medianStat(data.iso, sel);
        case Measure::MedianShutterSpeed: return medianStat(data.shutterSpeedS, sel);
        case Measure::AverageRating: {
            Stat s;
            s.total = sel.size();
            double sum = 0;
            for (const std::uint32_t i : sel) {
                if (data.rating.known(i)) {
                    ++s.known;
                    sum += data.rating.value(i);
                }
            }
            if (s.known > 0) {
                s.value = sum / static_cast<double>(s.known);
            }
            return s;
        }
        case Measure::EditedRate: return rateStat(data.editedAny, sel);
        case Measure::RejectedRate: return rateStat(data.rejected, sel);
        case Measure::PickedRate: return rateStat(data.picked, sel);
        case Measure::KeywordRate: {
            Stat s;
            s.total = sel.size();
            std::size_t withKeyword = 0;
            for (const std::uint32_t i : sel) {
                if (data.keywords.known(i)) {
                    ++s.known;
                    withKeyword += data.keywords.codes(i).empty() ? 0 : 1;
                }
            }
            if (s.known > 0) {
                s.value = static_cast<double>(withKeyword) / static_cast<double>(s.known);
            }
            return s;
        }
    }
    return {};
}

// Matrix

namespace {

// The label of a photo on one axis, and where it sorts (rank), or nothing when the value is not Known.
struct Placed {
    bool ok = false;
    std::string label;
    double rank = 0;
};

Placed place(const Dataset& d, const Axis& axis, const std::vector<Range>& ranges, std::size_t i) {
    Placed p;
    if (axis.numeric) {
        const Column<double>& col = column(d, axis.num);
        if (!col.known(i)) {
            return p;
        }
        const double v = col.value(i);
        for (std::size_t b = 0; b < ranges.size(); ++b) {
            if (v >= ranges[b].min && v <= ranges[b].max) {
                p.ok = true;
                p.label = ranges[b].label;
                p.rank = static_cast<double>(b);
                break;
            }
        }
        return p;  // a known value outside every bucket is not classifiable
    }
    const DimView view(d, axis.dim);
    if (view.state(i) != State::Known) {
        return p;
    }
    const std::int64_t k = view.key(i);
    p.ok = true;
    p.label = view.label(k);
    p.rank = static_cast<double>(k);
    return p;
}

bool numericOrder(const Axis& a) {
    return !a.numeric && (a.dim == Dim::Year || a.dim == Dim::Month || a.dim == Dim::Rating);
}

}  // namespace

Matrix crossTab(const Dataset& data, const Selection& sel, const Axis& rows, const Axis& cols,
                Measure what) {
    Matrix m;
    for (const Axis* a : {&rows, &cols}) {
        if (!a->numeric && (a->dim == Dim::Keyword || a->dim == Dim::ColorLabel)) {
            m.error = "keyword and color label cannot be a matrix axis";
            return m;
        }
    }
    const std::vector<Range> rowRanges =
        rows.numeric ? (rows.ranges.empty() ? defaultRanges(rows.num) : rows.ranges) : std::vector<Range>{};
    const std::vector<Range> colRanges =
        cols.numeric ? (cols.ranges.empty() ? defaultRanges(cols.num) : cols.ranges) : std::vector<Range>{};

    struct Key {
        double rank;
        std::string label;
        bool operator<(const Key& o) const { return rank != o.rank ? rank < o.rank : label < o.label; }
    };
    std::map<std::string, Key> rowKeys, colKeys;
    std::map<std::pair<std::string, std::string>, Selection> perCell;
    for (const std::uint32_t i : sel) {
        const Placed r = place(data, rows, rowRanges, i);
        const Placed c = place(data, cols, colRanges, i);
        if (!r.ok || !c.ok) {
            ++m.unclassified;
            continue;
        }
        ++m.classified;
        rowKeys.emplace(r.label, Key{r.rank, r.label});
        colKeys.emplace(c.label, Key{c.rank, c.label});
        perCell[{r.label, c.label}].push_back(i);
    }
    const auto order = [](const std::map<std::string, Key>& keys, bool byRank) {
        std::vector<Key> v;
        for (const auto& e : keys) {
            v.push_back(e.second);
        }
        if (byRank) {
            std::sort(v.begin(), v.end());
        } else {
            std::sort(v.begin(), v.end(), [](const Key& a, const Key& b) { return a.label < b.label; });
        }
        return v;
    };
    // Rank orders buckets and the integer dimensions; for text dictionaries it is only an arbitrary
    // code, so those are put in label order.
    const std::vector<Key> rk = order(rowKeys, rows.numeric || numericOrder(rows));
    const std::vector<Key> ck = order(colKeys, cols.numeric || numericOrder(cols));
    for (const Key& k : rk) m.rowLabels.push_back(k.label);
    for (const Key& k : ck) m.colLabels.push_back(k.label);
    m.cells.resize(rk.size() * ck.size());
    for (std::size_t r = 0; r < rk.size(); ++r) {
        for (std::size_t c = 0; c < ck.size(); ++c) {
            const auto it = perCell.find({rk[r].label, ck[c].label});
            if (it == perCell.end()) {
                continue;
            }
            Cell& cell = m.cells[r * ck.size() + c];
            cell.photos = it->second.size();
            cell.stat = measure(data, it->second, what);
        }
    }
    return m;
}

// Group summary

namespace {

std::vector<CountRow> head(std::vector<CountRow> rows, std::size_t n) {
    if (rows.size() > n) {
        rows.resize(n);
    }
    return rows;
}

std::vector<CountRow> topWholeFocalLengths(const Dataset& d, const Selection& sel, std::size_t n) {
    std::map<long long, std::size_t> perMm;
    for (const std::uint32_t i : sel) {
        if (d.focalLength.known(i)) {
            ++perMm[std::llround(d.focalLength.value(i))];
        }
    }
    std::vector<std::pair<long long, std::size_t>> v(perMm.begin(), perMm.end());
    std::stable_sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    std::vector<CountRow> out;
    for (std::size_t k = 0; k < v.size() && k < n; ++k) {
        CountRow row;
        row.label = std::to_string(v[k].first) + " mm";
        row.count = v[k].second;
        row.range = Range{static_cast<double>(v[k].first) - 0.5, static_cast<double>(v[k].first) + 0.5, row.label};
        out.push_back(row);
    }
    return out;
}

}  // namespace

Summary summarize(const Dataset& data, const Selection& sel) {
    Summary s;
    s.photos = sel.size();
    s.focalLength = measure(data, sel, Measure::MedianFocalLength);
    s.aperture = measure(data, sel, Measure::MedianAperture);
    s.iso = measure(data, sel, Measure::MedianIso);
    s.shutterSpeed = measure(data, sel, Measure::MedianShutterSpeed);
    s.rating = measure(data, sel, Measure::AverageRating);
    s.edited = measure(data, sel, Measure::EditedRate);
    s.rejected = measure(data, sel, Measure::RejectedRate);
    s.picked = measure(data, sel, Measure::PickedRate);
    s.keyword = measure(data, sel, Measure::KeywordRate);
    s.topFocalLengths = topWholeFocalLengths(data, sel, 3);
    s.topLenses = head(countBy(data, sel, Dim::Lens).rows, 3);
    s.topKeywords = head(countBy(data, sel, Dim::Keyword).rows, 3);
    s.topSources = head(countBy(data, sel, Dim::Source).rows, 3);
    s.topColorLabels = head(countBy(data, sel, Dim::ColorLabel).rows, 3);
    return s;
}

Quality quality(const Dataset& data, const Selection& sel) {
    // One entry per field: its name, its group and how to read its state on a row. The order is part of
    // the contract (a report is compared from one day to the next).
    struct Probe {
        const char* field;
        const char* group;
        std::function<State(std::size_t)> state;
    };
    const Dataset& d = data;
    const std::vector<Probe> probes = {
        {"taken_at", "shooting", [&d](std::size_t i) { return d.takenAt.state(i); }},
        {"camera", "shooting", [&d](std::size_t i) { return d.camera.state(i); }},
        {"lens", "shooting", [&d](std::size_t i) { return d.lens.state(i); }},
        {"focal_length", "shooting", [&d](std::size_t i) { return d.focalLength.state(i); }},
        {"aperture", "shooting", [&d](std::size_t i) { return d.aperture.state(i); }},
        {"iso", "shooting", [&d](std::size_t i) { return d.iso.state(i); }},
        {"shutter_speed_s", "shooting", [&d](std::size_t i) { return d.shutterSpeedS.state(i); }},
        {"latitude", "place", [&d](std::size_t i) { return d.latitude.state(i); }},
        {"longitude", "place", [&d](std::size_t i) { return d.longitude.state(i); }},
        {"rating", "development", [&d](std::size_t i) { return d.rating.state(i); }},
        {"rejected", "development", [&d](std::size_t i) { return d.rejected.state(i); }},
        {"edited_any", "development", [&d](std::size_t i) { return d.editedAny.state(i); }},
        {"picked", "development", [&d](std::size_t i) { return d.picked.state(i); }},
        {"keywords", "development", [&d](std::size_t i) { return d.keywords.state(i); }},
        {"color_labels", "development", [&d](std::size_t i) { return d.colorLabels.state(i); }},
        {"source", "development", [&d](std::size_t i) { return d.source.state(i); }},
    };

    Quality q;
    q.photos = sel.size();
    q.fields.resize(probes.size());
    for (std::size_t p = 0; p < probes.size(); ++p) {
        q.fields[p].field = probes[p].field;
        q.fields[p].group = probes[p].group;
    }
    // Groups in order of first appearance, each with its own counters.
    std::vector<std::vector<std::size_t>> members;
    for (std::size_t p = 0; p < probes.size(); ++p) {
        std::size_t g = 0;
        while (g < q.groups.size() && q.groups[g].group != probes[p].group) ++g;
        if (g == q.groups.size()) {
            q.groups.push_back({probes[p].group, {}, 0, 0});
            members.emplace_back();
        }
        q.groups[g].fields.push_back(probes[p].field);
        members[g].push_back(p);
    }
    for (const std::uint32_t row : sel) {
        std::vector<bool> known(probes.size());
        for (std::size_t p = 0; p < probes.size(); ++p) {
            const State s = probes[p].state(row);
            known[p] = s == State::Known;
            if (s == State::Known) ++q.fields[p].known;
            else if (s == State::Absent) ++q.fields[p].absent;
            else ++q.fields[p].unusable;
        }
        for (std::size_t g = 0; g < members.size(); ++g) {
            std::size_t have = 0;
            for (const std::size_t p : members[g]) have += known[p] ? 1 : 0;
            if (have == members[g].size()) ++q.groups[g].complete;
            if (have == 0) ++q.groups[g].empty;
        }
    }
    return q;
}

}  // namespace sillage

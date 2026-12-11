// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "sillage/dataset.h"

namespace sillage {

// What a photo can be grouped or filtered by (text and small integers).
enum class Dim {
    Camera, Lens, FileType, Folder, Context, Subject, Year, Month,
    Rating, Rejected, Picked, Edited, Source,
    ColorLabel,  // a photo may carry several: it counts once per label
    Keyword      // same
};

// What a photo can be measured or bucketed by (real numbers).
enum class NumDim { FocalLength, Aperture, Iso, ShutterSpeed };

// A bucket of values, both ends included.
struct Range {
    double min = 0;
    double max = 0;
    std::string label;
};

// The buckets used when a caller gives none: usual focal lengths of the 24x36 format, ISO stops,
// aperture and shutter-speed steps. They read the raw values, they never replace them.
const std::vector<Range>& defaultRanges(NumDim dim);

// A filter keeps a photo when it passes every part: several choices inside a dimension are an OR,
// the dimensions together are an AND. A dimension whose value is not Known never passes a filter
// on that dimension.
//
// Categories are chosen by label, so a filter written for one dataset reads the same on another:
// the text for text dimensions, decimal digits for Year, Month and Rating, "true" or "false" for
// Rejected, Picked and Edited, the folder label (or "#<id>" without a label) for Folder.
struct Filter {
    std::map<Dim, std::vector<std::string>> categories;
    std::map<NumDim, std::vector<Range>> ranges;
    std::optional<int> yearFrom, yearTo;
    // Cameras left out of the practice, and cameras the photographer owns. A photo without a known
    // camera is never removed by either: it is often the photographer's own.
    std::vector<std::string> excludedCameras;
    std::vector<std::string> ownedCameras;
};

// The rows (indices into the dataset) that pass a filter, in dataset order.
using Selection = std::vector<std::uint32_t>;
Selection selectAll(const Dataset& data);
Selection select(const Dataset& data, const Filter& filter);

struct CountRow {
    std::string label;
    std::size_t count = 0;
    std::optional<Range> range;  // set for histograms: the bucket the row stands for
};

// How many photos of the selection have the information, and why the others do not. The three
// numbers add up to `total`, so "computed on 24 000 of 26 000 photos" can say what is missing.
struct Counts {
    std::vector<CountRow> rows;
    std::size_t total = 0;
    std::size_t known = 0;
    std::size_t absent = 0;
    std::size_t unusable = 0;
};

// One row per value, most frequent first, equal counts in label order (byte order, not locale).
Counts countBy(const Dataset& data, const Selection& selection, Dim dim);

// One row per non-empty bucket, in bucket order. Empty `ranges` means defaultRanges(dim). A value is
// counted in the first bucket that holds it; a known value outside every bucket is known but listed
// nowhere.
Counts histogram(const Dataset& data, const Selection& selection, NumDim dim,
                 const std::vector<Range>& ranges = {});

// Measures, matrix and group summary

// A number computed over a set of photos, with the denominator it was computed on. `value` is
// empty when no photo of the set has the information (never a 0 standing for "unknown").
struct Stat {
    std::optional<double> value;
    std::size_t known = 0;  // photos that had the information
    std::size_t total = 0;  // photos in the set
};

enum class Measure {
    Count,                // number of photos (every photo counts)
    MedianFocalLength,    // mm
    MedianAperture,       // f-number
    MedianIso,
    MedianShutterSpeed,   // seconds
    AverageRating,        // over the rated photos
    EditedRate,           // 0..1, over the photos where the edited state is known
    RejectedRate,
    PickedRate,
    KeywordRate           // share of the known keyword lists that are not empty
};

Stat measure(const Dataset& data, const Selection& selection, Measure what);

// One side of a matrix: a text or integer dimension, or a numeric one cut into buckets
// (empty `ranges` means defaultRanges). Keyword and ColorLabel cannot be an axis: a photo would
// land in several cells.
struct Axis {
    bool numeric = false;
    Dim dim = Dim::Camera;
    NumDim num = NumDim::FocalLength;
    std::vector<Range> ranges;

    static Axis category(Dim d) { Axis a; a.dim = d; return a; }
    static Axis buckets(NumDim n, std::vector<Range> r = {}) {
        Axis a; a.numeric = true; a.num = n; a.ranges = std::move(r); return a;
    }
};

struct Cell {
    std::size_t photos = 0;
    Stat stat;  // the measure asked for, over the photos of the cell
};

// Every cell holds the photos whose row and column values are both known. Rows and columns come in
// a natural order: numeric for Year, Month and Rating, bucket order for ranges, label order (bytes,
// not locale) for the rest. The caller decides how many to display.
struct Matrix {
    std::string error;  // set instead of a result when an axis is not usable
    std::vector<std::string> rowLabels, colLabels;
    std::vector<Cell> cells;  // row-major: cells[row * colLabels.size() + col]
    std::size_t classified = 0;    // photos placed in a cell
    std::size_t unclassified = 0;  // photos left out: an axis value was missing or unusable
};

Matrix crossTab(const Dataset& data, const Selection& selection, const Axis& rows, const Axis& cols,
                Measure what);

// What the page shows to compare two groups of photos, in one pass over each: the same numbers for
// both, so a difference cannot come from two different ways of counting.
struct Summary {
    std::size_t photos = 0;
    Stat focalLength, aperture, iso, shutterSpeed;  // medians
    Stat rating, edited, rejected, picked, keyword;
    std::vector<CountRow> topFocalLengths;  // whole millimetres, at most 3
    std::vector<CountRow> topLenses;        // at most 3
    std::vector<CountRow> topKeywords, topSources, topColorLabels;
};

Summary summarize(const Dataset& data, const Selection& selection);

// Data quality
// How much of each field a set of photos really has, told in the three states of a value: Known,
// Absent (nobody gave it) and Unusable (given, but not readable). A statistic that uses a field
// can say on how many photos it stands, and a missing field is never read as a zero.
struct FieldQuality {
    std::string field;  // same name as the dataset column ("taken_at", "focal_length", ...)
    std::string group;  // "shooting", "place" or "development"
    std::size_t known = 0, absent = 0, unusable = 0;
};
// For one group: photos that have every field of the group, and photos that have none of them.
// "Development" is rarely complete (a photo has few of its fields), "empty" there means that no
// sidecar or catalog said anything about the photo.
struct GroupQuality {
    std::string group;
    std::vector<std::string> fields;
    std::size_t complete = 0, empty = 0;
};
struct Quality {
    std::size_t photos = 0;
    std::vector<FieldQuality> fields;  // fixed order, so a report can be compared from a day to the next
    std::vector<GroupQuality> groups;
};
Quality quality(const Dataset& data, const Selection& selection);

}  // namespace sillage

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include <algorithm>
#include <string>
#include <vector>

#include "check.h"
#include "sillage/analysis.h"
#include "sillage/datetime.h"

using namespace sillage;

namespace {

Photo shot(const char* when, const char* camera, double focal, int rating) {
    Photo p;
    if (when) p.takenAt = Value<std::int64_t>::known(*parseLocalDateTime(when));
    if (camera) p.camera = Value<std::string>::known(camera);
    if (focal > 0) p.focalLength = Value<double>::known(focal);
    if (rating >= 0) p.rating = Value<std::int32_t>::known(rating);
    return p;
}

}  // namespace

int main() {
    DatasetBuilder b;
    Photo p0 = shot("2020-05-01 10:00:00", "A", 35, 3);
    p0.keywords = Value<std::vector<std::string>>::known({"dog", "park"});
    p0.rejected = Value<bool>::known(false);
    b.add(p0);
    Photo p1 = shot("2020-06-01 10:00:00", "A", 35, 5);
    p1.keywords = Value<std::vector<std::string>>::known({"dog"});
    b.add(p1);
    Photo p2 = shot("2021-01-15", "B", 50, 3);  // date only
    p2.keywords = Value<std::vector<std::string>>::known({});  // known and empty
    p2.rejected = Value<bool>::known(true);
    b.add(p2);
    Photo p3 = shot(nullptr, "B", 24.0, -1);  // no date, no rating
    p3.iso = Value<double>::unusable();
    b.add(p3);
    b.add(shot("2021-07-04 08:30:00", nullptr, 0, 3));  // no camera, no focal length
    const DatasetPtr ds = b.build();

    // Year and month follow the date, with its state.
    CHECK_EQ(ds->year.value(0), 2020);
    CHECK_EQ(ds->month.value(1), 6);
    CHECK_EQ(ds->year.value(2), 2021);
    CHECK(ds->year.state(3) == State::Absent);

    const Selection all = selectAll(*ds);
    CHECK_EQ(all.size(), 5u);

    // countBy: most frequent first, ties by label; missing information is reported, not counted.
    const Counts cams = countBy(*ds, all, Dim::Camera);
    CHECK_EQ(cams.total, 5u);
    CHECK_EQ(cams.known, 4u);
    CHECK_EQ(cams.absent, 1u);
    CHECK_EQ(cams.unusable, 0u);
    CHECK_EQ(cams.rows.size(), 2u);
    CHECK_EQ(cams.rows[0].label, std::string("A"));
    CHECK_EQ(cams.rows[0].count, 2u);
    CHECK_EQ(cams.rows[1].label, std::string("B"));

    // A multi-valued dimension counts once per value; an empty list is known and adds no row.
    const Counts kws = countBy(*ds, all, Dim::Keyword);
    CHECK_EQ(kws.known, 3u);
    CHECK_EQ(kws.absent, 2u);
    CHECK_EQ(kws.rows.size(), 2u);
    CHECK_EQ(kws.rows[0].label, std::string("dog"));
    CHECK_EQ(kws.rows[0].count, 2u);

    // Booleans read as "true" and "false"; the third state stays outside the rows.
    const Counts rej = countBy(*ds, all, Dim::Rejected);
    CHECK_EQ(rej.known, 2u);
    CHECK_EQ(rej.absent, 3u);

    // Histogram: first matching bucket, in bucket order, empty buckets left out.
    const Counts foc = histogram(*ds, all, NumDim::FocalLength);
    CHECK_EQ(foc.known, 4u);
    CHECK_EQ(foc.absent, 1u);
    CHECK_EQ(foc.rows.size(), 3u);  // 24, 35 and 50 mm, in their spans
    CHECK_EQ(foc.rows[0].label, std::string("24-27 mm"));
    CHECK_EQ(foc.rows[1].label, std::string("35-39 mm"));
    CHECK_EQ(foc.rows[1].count, 2u);
    CHECK(foc.rows[1].range.has_value());
    CHECK_EQ(foc.outside, 0u);
    // The default focal spans leave no value out, however long or in between.
    for (const double mm : {8.0, 15.9, 16.0, 27.5, 44.0, 150.0, 280.0, 400.0, 560.0, 700.0, 999.5, 1000.0, 1200.0}) {
        const auto& spans = defaultRanges(NumDim::FocalLength);
        CHECK_EQ(std::count_if(spans.begin(), spans.end(), [mm](const Range& r) { return mm >= r.min && mm <= r.max; }), 1);
    }
    // Detailed short focal lengths: still one span for every value, 7, 9 and 14 mm apart, and nothing changes from 16 mm up.
    const auto& fine = detailedRanges(NumDim::FocalLength);
    for (const double mm : {4.5, 7.0, 7.9, 8.0, 9.0, 14.0, 15.9, 16.0, 400.0})
        CHECK_EQ(std::count_if(fine.begin(), fine.end(), [mm](const Range& r) { return mm >= r.min && mm <= r.max; }), 1);
    const auto spanOf = [&fine](double mm) {
        return std::find_if(fine.begin(), fine.end(), [mm](const Range& r) { return mm >= r.min && mm <= r.max; })->label;
    };
    CHECK_EQ(spanOf(7.0), std::string("≤7 mm"));
    CHECK_EQ(spanOf(9.0), std::string("8-9 mm"));
    CHECK_EQ(spanOf(14.0), std::string("14-15 mm"));
    CHECK_EQ(spanOf(16.0), std::string("16-19 mm"));
    CHECK_EQ(detailedRanges(NumDim::Iso).size(), defaultRanges(NumDim::Iso).size());
    const Counts iso = histogram(*ds, all, NumDim::Iso);
    CHECK_EQ(iso.unusable, 1u);
    CHECK_EQ(iso.known, 0u);
    // A known value that fits no bucket is counted as such, and appears in no row: the rows add up to known - outside.
    const Counts narrow = histogram(*ds, all, NumDim::FocalLength, {{30, 40, "mid"}});
    CHECK_EQ(narrow.known, 4u);
    CHECK_EQ(narrow.outside, 2u);  // 24 and 50 mm
    std::size_t inRows = 0;
    for (const CountRow& r : narrow.rows) inRows += r.count;
    CHECK_EQ(inRows + narrow.outside, narrow.known);

    // Filter: OR inside a dimension, AND between dimensions.
    Filter f;
    f.categories[Dim::Camera] = {"A", "B"};
    f.categories[Dim::Rating] = {"3"};
    const Selection s1 = select(*ds, f);
    CHECK_EQ(s1.size(), 2u);  // rows 0 and 2
    CHECK_EQ(s1[0], 0u);
    CHECK_EQ(s1[1], 2u);

    // A dimension that is not known never passes a filter on that dimension.
    Filter byRating;
    byRating.categories[Dim::Rating] = {"3", "5"};
    CHECK_EQ(select(*ds, byRating).size(), 4u);  // row 3 has no rating

    // A label that does not exist in this dataset keeps nothing.
    Filter nobody;
    nobody.categories[Dim::Camera] = {"Z"};
    CHECK_EQ(select(*ds, nobody).size(), 0u);

    // Range filter, period, and the camera scope.
    Filter wide;
    wide.ranges[NumDim::FocalLength] = {{30, 60, "normal"}};
    CHECK_EQ(select(*ds, wide).size(), 3u);
    Filter period;
    period.yearFrom = 2021;
    CHECK_EQ(select(*ds, period).size(), 2u);  // the undated photo is out
    Filter scope;
    scope.excludedCameras = {"A"};
    CHECK_EQ(select(*ds, scope).size(), 3u);  // the photo without camera stays
    Filter owned;
    owned.ownedCameras = {"A"};
    CHECK_EQ(select(*ds, owned).size(), 3u);  // rows 0, 1 and the one without camera
    owned.dropUnknownCamera = true;
    CHECK_EQ(select(*ds, owned).size(), 2u);  // asked for the owned cameras alone: the photo without camera goes
    scope.dropUnknownCamera = true;
    CHECK_EQ(select(*ds, scope).size(), 3u);  // without owned cameras the option changes nothing

    // Counting a filtered selection.
    const Counts after2020 = countBy(*ds, select(*ds, period), Dim::Month);
    CHECK_EQ(after2020.total, 2u);
    CHECK_EQ(after2020.rows.size(), 2u);

    CHECK(!defaultRanges(NumDim::Iso).empty());

    // Measures: medians over the known values only, rates over the photos where the state is known.
    const Stat med = measure(*ds, all, Measure::MedianFocalLength);
    CHECK_EQ(med.known, 4u);
    CHECK_EQ(med.total, 5u);
    CHECK(med.value.has_value());
    CHECK_EQ(*med.value, 35.0);  // 24, 35, 35, 50: the middle pair averages to 35
    const Stat avg = measure(*ds, all, Measure::AverageRating);
    CHECK_EQ(avg.known, 4u);
    CHECK_EQ(*avg.value, 3.5);
    const Stat rejRate = measure(*ds, all, Measure::RejectedRate);
    CHECK_EQ(rejRate.known, 2u);
    CHECK_EQ(*rejRate.value, 0.5);
    const Stat noIso = measure(*ds, all, Measure::MedianIso);
    CHECK(!noIso.value.has_value());  // nothing known: no number, never a 0
    CHECK_EQ(noIso.known, 0u);
    const Stat counted = measure(*ds, all, Measure::Count);
    CHECK_EQ(*counted.value, 5.0);

    // Cross tabulation: only photos with both values known land in a cell.
    const Matrix mx = crossTab(*ds, all, Axis::category(Dim::Camera), Axis::category(Dim::Year), Measure::Count);
    CHECK(mx.error.empty());
    CHECK_EQ(mx.classified, 3u);  // A/2020 x2, B/2021; the undated and the camera-less ones are left out
    CHECK_EQ(mx.unclassified, 2u);
    CHECK_EQ(mx.rowLabels.size(), 2u);
    CHECK_EQ(mx.colLabels.size(), 2u);
    CHECK_EQ(mx.colLabels[0], std::string("2020"));  // years in numeric order
    CHECK_EQ(mx.cells[0].photos, 2u);                // A, 2020
    CHECK_EQ(mx.cells[1].photos, 0u);                // A, 2021
    CHECK_EQ(mx.cells[3].photos, 1u);                // B, 2021
    const Matrix withMedian = crossTab(*ds, all, Axis::category(Dim::Camera), Axis::buckets(NumDim::FocalLength),
                                       Measure::AverageRating);
    CHECK(withMedian.error.empty());
    CHECK(crossTab(*ds, all, Axis::category(Dim::Keyword), Axis::category(Dim::Year), Measure::Count)
              .error.size() > 0);  // a multi-valued dimension cannot be an axis

    // Summary of a group.
    const Summary sm = summarize(*ds, select(*ds, wide));
    CHECK_EQ(sm.photos, 3u);
    CHECK(sm.focalLength.value.has_value());
    CHECK_EQ(sm.topFocalLengths.size(), 2u);
    CHECK_EQ(sm.topFocalLengths[0].label, std::string("35 mm"));
    CHECK_EQ(sm.topFocalLengths[0].count, 2u);
    CHECK(!sm.topLenses.size());

    // Data quality: the three states are told apart, and the groups count complete and empty photos.
    {
        DatasetBuilder qb;
        Photo full;  // every shooting field known
        full.takenAt = Value<std::int64_t>::known(*parseLocalDateTime("2020-05-01 10:00:00"));
        full.camera = Value<std::string>::known("A");
        full.lens = Value<std::string>::known("L");
        full.focalLength = Value<double>::known(35);
        full.aperture = Value<double>::known(2.8);
        full.iso = Value<double>::known(200);
        full.shutterSpeedS = Value<double>::known(0.01);
        full.rating = Value<std::int32_t>::known(3);
        qb.add(full);
        Photo odd;  // an unreadable date, no camera
        odd.takenAt = Value<std::int64_t>::unusable();
        odd.focalLength = Value<double>::known(50);
        qb.add(odd);
        qb.add(Photo{});  // nothing at all
        const DatasetPtr qd = qb.build();
        const Quality q = quality(*qd, selectAll(*qd));
        CHECK_EQ(q.photos, 3u);
        CHECK_EQ(q.fields.size(), 19u);  // the sixteen of before, "developed", and who developed and who edited
        CHECK_EQ(q.fields[0].field, std::string("taken_at"));
        CHECK_EQ(q.fields[0].known, 1u);
        CHECK_EQ(q.fields[0].unusable, 1u);
        CHECK_EQ(q.fields[0].absent, 1u);
        CHECK(q.fields[0].knownRate > 0.333 && q.fields[0].knownRate < 0.334);   // 1 of 3
        CHECK(q.fields[3].knownRate > 0.666 && q.fields[3].knownRate < 0.667);   // 2 of 3
        CHECK_EQ(q.fields[3].field, std::string("focal_length"));
        CHECK_EQ(q.fields[3].known, 2u);
        for (const FieldQuality& fq : q.fields) CHECK_EQ(fq.known + fq.absent + fq.unusable, 3u);
        CHECK_EQ(q.groups.size(), 3u);
        CHECK_EQ(q.groups[0].group, std::string("shooting"));
        CHECK_EQ(q.groups[0].complete, 1u);  // only the first photo has all seven
        CHECK_EQ(q.groups[0].empty, 1u);     // the last one has none (the unusable date does not count as known)
        CHECK_EQ(q.groups[1].group, std::string("place"));
        CHECK_EQ(q.groups[1].empty, 3u);
        CHECK_EQ(q.groups[2].group, std::string("development"));
        CHECK_EQ(q.groups[2].empty, 2u);  // a known rating makes the first photo non-empty
        // A rating of 0 is "not rated": absent, so it neither makes a photo non-empty nor weighs in an average.
        DatasetBuilder rb;
        Photo unrated, rated;
        unrated.rating = Value<std::int32_t>::known(0);
        rated.rating = Value<std::int32_t>::known(4);
        rb.add(unrated);
        rb.add(rated);
        const DatasetPtr rd = rb.build();
        CHECK(rd->rating.state(0) == State::Absent);
        CHECK(rd->rating.known(1));
        const Stat average = measure(*rd, selectAll(*rd), Measure::AverageRating);
        CHECK(average.value && *average.value == 4.0);
        CHECK_EQ(average.known, 1u);
        CHECK_EQ(average.total, 2u);
        CHECK_EQ(countBy(*rd, selectAll(*rd), Dim::Rating).absent, 1u);
        // A selection narrows the report.
        Filter onlyA;
        onlyA.categories[Dim::Camera] = {"A"};
        CHECK_EQ(quality(*qd, select(*qd, onlyA)).photos, 1u);
    }
    {   // Focus points: the centre cell, the two views kept apart, a shot without a position counted as such
        DatasetBuilder af;
        Photo p;
        p.afX = p.afY = Value<double>::known(0.5);
        p.afPortrait = Value<bool>::known(false);
        af.add(p);
        p.afX = Value<double>::known(1.0);  // the right edge stays in the last column
        p.afPortrait = Value<bool>::known(true);
        af.add(p);
        af.add(Photo{});
        const DatasetPtr d = af.build();
        const AfMap m = afMapOf(*d, Selection{0, 1, 2});
        CHECK(m.shots == 3 && m.located == 2 && m.landscape.shots == 1 && m.portrait.shots == 1);
        CHECK(m.landscape.cells[4 * kAfColumns + 4] == 1);
        CHECK(m.portrait.cells[4 * kAfColumns + 8] == 1);
    }
    return TEST_RESULT();
}

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include <string>

#include "check.h"
#include "sillage/analysis.h"
#include "sillage/datetime.h"
#include "sillage/exiftool.h"

using namespace sillage;

namespace {

// A shot with a date, a camera, a lens and a focal length (35 mm equivalent equals the real one here).
Photo shot(const char* when, const char* camera, const char* lens, double focal) {
    Photo p;
    p.takenAt = Value<std::int64_t>::known(*parseLocalDateTime(when));
    p.camera = Value<std::string>::known(camera);
    p.lens = Value<std::string>::known(lens);
    p.focalLength = Value<double>::known(focal);
    p.focalLength35 = Value<double>::known(focal);
    p.aperture = Value<double>::known(2.8);
    p.iso = Value<double>::known(200);
    p.shutterSpeedS = Value<double>::known(0.004);
    return p;
}

const CountRow* row(const Counts& c, const std::string& label) {
    for (const CountRow& r : c.rows)
        if (r.label == label) return &r;
    return nullptr;
}

}  // namespace

int main() {
    // The exposure mode, picture style and compensation are read from the raw ExifTool tags.
    {
        Photo p;
        applyShootingExtras(p, R"j({"ExposureProgram":3,"FilmMode":"F0/Standard (Provia)","ExposureCompensation":-0.33})j");
        CHECK(p.exposureProgram.isKnown() && p.exposureProgram.value == "aperture_priority");
        CHECK(p.pictureStyle.isKnown() && p.pictureStyle.value == "F0/Standard (Provia)");
        CHECK(p.exposureCompensation.isKnown() && p.exposureCompensation.value < -0.3);

        Photo none;
        applyShootingExtras(none, R"({"ExposureProgram":0})");  // "not defined" says nothing
        CHECK(!none.exposureProgram.isKnown() && none.exposureProgram.state == State::Absent);
        Photo unread;
        applyShootingExtras(unread, "");  // the file was never read
        CHECK(unread.exposureProgram.state == State::Absent && unread.pictureStyle.state == State::Absent);
        Photo broken;
        applyShootingExtras(broken, "{not json");
        CHECK(broken.exposureProgram.state == State::Unusable);
    }

    DatasetBuilder b;
    // Eight shots with a 35 mm prime (one focal length), one more of its raw+jpeg twin, three with a zoom.
    for (int i = 0; i < 8; ++i) {
        Photo p = shot(i < 4 ? "2022-03-05 08:10:00" : "2023-07-09 18:40:00", "Cam A", "Prime 35", 35);
        p.exposureProgram = Value<std::string>::known(i < 6 ? "aperture_priority" : "manual");
        p.pictureStyle = Value<std::string>::known("Standard");
        p.fileKind = Value<std::string>::known(i == 0 ? "raw+jpeg" : "raw");
        p.editedAny = Value<bool>::known(i < 2);
        b.add(p);
    }
    Photo twin = shot("2022-03-05 08:10:00", "Cam A", "Prime 35", 35);
    twin.fileKind = Value<std::string>::known("jpeg_of_pair");
    b.add(twin);
    const double zoomFocals[3] = {24, 70, 100};
    for (double f : zoomFocals) {
        Photo p = shot("2023-12-24 12:00:00", "Cam B", "Zoom 24-100", f);
        p.exposureCompensation = Value<double>::known(f == 24 ? -0.67 : 0.0);
        b.add(p);
    }
    Photo rare = shot("2023-12-25 12:00:00", "Cam B", "Rare lens", 50);  // too few shots to tell prime from zoom
    b.add(rare);
    const DatasetPtr ds = b.build();
    const Profile p = profile(*ds, selectAll(*ds));

    CHECK_EQ(p.photos, std::size_t(13));
    CHECK_EQ(p.shots, std::size_t(12));  // the jpeg twin is the same shot as its raw
    CHECK_EQ(p.fileKind.total, std::size_t(12));
    CHECK(row(p.fileKind, "jpeg_of_pair") == nullptr);
    CHECK_EQ(row(p.fileKind, "raw")->count, std::size_t(7));
    CHECK_EQ(row(p.fileKind, "raw+jpeg")->count, std::size_t(1));
    CHECK_EQ(p.fileKind.absent, std::size_t(4));  // the zoom and rare-lens shots say nothing of their files

    // Exposure mode: 6 aperture priority and 2 manual, the other shots are absent, never counted as a mode.
    CHECK_EQ(row(p.exposureProgram, "aperture_priority")->count, std::size_t(6));
    CHECK_EQ(row(p.exposureProgram, "manual")->count, std::size_t(2));
    CHECK_EQ(p.exposureProgram.known, std::size_t(8));
    CHECK_EQ(p.exposureProgram.absent, std::size_t(4));

    // Prime or zoom is told from the focal lengths of the lens; a lens seen too rarely says nothing.
    CHECK_EQ(row(p.lensKind, "prime")->count, std::size_t(8));
    CHECK_EQ(row(p.lensKind, "zoom")->count, std::size_t(3));
    CHECK_EQ(p.lensKind.absent, std::size_t(1));

    // Development and medians, over the shots.
    CHECK(p.edited.value && *p.edited.value == 0.25);  // 2 of the 8 shots where it is known, not of the 12
    CHECK_EQ(p.edited.known, std::size_t(8));
    CHECK(p.focalLength35.value && *p.focalLength35.value == 35);
    CHECK(p.exposureCompensation.value && *p.exposureCompensation.value == 0.0);
    CHECK_EQ(row(p.compensations, "-2/3 to -1/3 EV")->count, std::size_t(1));

    // Concentration: 8 of 12 shots at 35 mm, plus one each at 24, 70, 100, 50.
    CHECK(p.topFocalShare.value && *p.topFocalShare.value > 0.83 && *p.topFocalShare.value < 0.84);  // 10 of 12
    CHECK_EQ(p.topFocalLengths35[0].label, std::string("35 mm"));
    CHECK_EQ(p.topFocalLengths35[0].count, std::size_t(8));
    CHECK_EQ(p.focalLengthsUsed, std::size_t(5));  // five lengths hold at least 2 % of the shots

    // Rhythm: dates are counted in calendar order, empty months kept.
    CHECK_EQ(p.byYear.rows.size(), std::size_t(2));
    CHECK_EQ(p.byYear.rows[0].label, std::string("2022"));
    CHECK_EQ(p.byYear.rows[0].count, std::size_t(4));
    CHECK_EQ(p.byMonth.rows.size(), std::size_t(12));
    CHECK_EQ(p.byMonth.rows[2].count, std::size_t(4));   // March
    CHECK_EQ(p.byMonth.rows[11].count, std::size_t(4));  // December
    CHECK_EQ(p.byMonth.rows[0].count, std::size_t(0));   // January is a gap, not a missing row
    CHECK_EQ(p.byWeekday.rows.size(), std::size_t(7));
    CHECK_EQ(p.byWeekday.rows[5].label, std::string("sat"));  // 2022-03-05 was a Saturday
    CHECK_EQ(p.byWeekday.rows[5].count, std::size_t(4));
    CHECK_EQ(p.byHour.rows[8].count, std::size_t(4));
    CHECK_EQ(p.activeDays, std::size_t(4));  // 2022-03-05, 2023-07-09, 2023-12-24 and 2023-12-25
    CHECK(p.shotsPerActiveDay.value.has_value());

    // Equipment and the years it was used in.
    CHECK_EQ(p.cameras[0].label, std::string("Cam A"));
    CHECK_EQ(p.cameras[0].shots, std::size_t(8));
    CHECK_EQ(p.cameras[0].firstYear, 2022);
    CHECK_EQ(p.cameras[0].lastYear, 2023);
    CHECK_EQ(p.cameras[1].firstYear, 2023);

    // Picture styles are told per camera.
    CHECK_EQ(p.stylesByCamera[0].camera, std::string("Cam A"));
    CHECK_EQ(p.stylesByCamera[0].styles[0].label, std::string("Standard"));

    // An empty selection tells nothing and invents nothing.
    const Profile empty = profile(*ds, Selection{});
    CHECK_EQ(empty.shots, std::size_t(0));
    CHECK(!empty.focalLength35.value && !empty.topFocalShare.value);
    return 0;
}

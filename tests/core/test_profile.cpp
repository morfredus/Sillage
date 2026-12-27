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

        // A code ExifTool has no name for is printed "Unknown (47385)": that is no style (a Ricoh GR III writes one), and the
        // next tag that holds a real name still wins.
        Photo unnamed;
        applyShootingExtras(unnamed, R"j({"ImageTone":"Unknown (47385)"})j");
        CHECK(!unnamed.pictureStyle.isKnown() && unnamed.pictureStyle.state == State::Absent);
        Photo second;
        applyShootingExtras(second, R"j({"ImageTone":"Unknown (7)","PictureStyle":"Landscape"})j");
        CHECK(second.pictureStyle.isKnown() && second.pictureStyle.value == "Landscape");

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

    // Focal lengths really used, per lens and per camera: the twin is not counted twice.
    CHECK_EQ(p.focalByLens.size(), std::size_t(3));
    CHECK_EQ(p.focalByLens[0].label, std::string("Prime 35"));
    CHECK_EQ(p.focalByLens[0].shots, std::size_t(8));
    CHECK(p.focalByLens[0].lowest && *p.focalByLens[0].lowest == 35 && *p.focalByLens[0].highest == 35);
    CHECK_EQ(p.focalByLens[0].top[0].count, std::size_t(8));
    CHECK_EQ(p.focalByLens[1].label, std::string("Zoom 24-100"));
    CHECK(p.focalByLens[1].lowest && *p.focalByLens[1].lowest == 24 && *p.focalByLens[1].median == 70 && *p.focalByLens[1].highest == 100);
    CHECK_EQ(p.focalByLens[1].ranges.rows.size(), std::size_t(3));
    CHECK_EQ(p.focalByCamera[0].label, std::string("Cam A"));
    CHECK_EQ(p.focalByCamera[1].shots, std::size_t(4));

    // Make by make: camera with lens, the camera with most shots first.
    CHECK_EQ(p.focalByMake.size(), std::size_t(3));  // Cam A + Prime 35, Cam B + Zoom 24-100, Cam B + Rare lens
    CHECK_EQ(p.focalByMake[0].camera, std::string("Cam A"));
    CHECK_EQ(p.focalByMake[0].lens, std::string("Prime 35"));
    CHECK_EQ(p.focalByMake[0].shots, std::size_t(8));
    CHECK_EQ(p.focalByMake[1].lens, std::string("Zoom 24-100"));
    CHECK(p.focalByMake[1].median && *p.focalByMake[1].median == 70);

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

    // The makes: the cameras with their models confused. No make known gives no list.
    CHECK(p.makes.empty());
    {
        DatasetBuilder mb;
        for (const char* model : {"D700", "D700", "D850"}) {
            Photo n = shot("2022-03-05 08:00:00", model, "L", 35);
            n.make = Value<std::string>::known("Nikon");
            mb.add(n);
        }
        Photo c = shot("2023-04-05 08:00:00", "EOS R", "L", 35);
        c.make = Value<std::string>::known("Canon");
        mb.add(c);
        const DatasetPtr md = mb.build();
        const Profile mp = profile(*md, selectAll(*md));
        CHECK_EQ(mp.makes.size(), std::size_t(2));
        CHECK_EQ(mp.makes[0].label, std::string("Nikon"));
        CHECK_EQ(mp.makes[0].shots, std::size_t(3));      // two models, one make
        CHECK_EQ(mp.makes[1].firstYear, 2023);
    }

    // Picture styles are told per camera.
    CHECK_EQ(p.stylesByCamera[0].camera, std::string("Cam A"));
    CHECK_EQ(p.stylesByCamera[0].styles[0].label, std::string("Standard"));

    // A dozen shots are too few to state any figure of the practice.
    CHECK(p.observations.empty());

    // An empty selection tells nothing and invents nothing.
    const Profile empty = profile(*ds, Selection{});
    CHECK_EQ(empty.shots, std::size_t(0));
    CHECK(!empty.focalLength35.value && !empty.topFocalShare.value);
    CHECK(empty.observations.empty());

    // Fifty shots with known counts: a zoom of Cam A (24 mm x15, 70 mm x15, 50 mm x10; f/2.8 x28 and f/8 x12; ten shots each
    // on a Saturday of July, August and September, ten on a Wednesday of January) and ten shots of a 50 mm prime of Cam B
    // (f/8, a Wednesday of January).
    DatasetBuilder many;
    const char* const saturdays[3] = {"2022-07-02 10:00:00", "2022-08-06 10:00:00", "2022-09-03 10:00:00"};
    for (int i = 0; i < 40; ++i) {
        const double focal = i < 15 ? 24 : (i < 30 ? 70 : 50);
        Photo z = shot(i < 30 ? saturdays[i % 3] : "2022-01-05 10:00:00", "Cam A", "Zoom 24-70", focal);
        z.aperture = Value<double>::known(i < 28 ? 2.8 : 8.0);
        z.context = Value<std::string>::known("Travel");
        many.add(z);
    }
    for (int i = 0; i < 10; ++i) {
        Photo q = shot("2022-01-05 10:00:00", "Cam B", "Prime 50", 50);
        q.aperture = Value<double>::known(8.0);
        many.add(q);
    }
    const DatasetPtr big = many.build();
    const Profile q = profile(*big, selectAll(*big));
    CHECK_EQ(q.observations.size(), std::size_t(5));
    const auto find = [&q](const char* kind) -> const Observation* {
        for (const Observation& o : q.observations)
            if (o.kind == kind) return &o;
        return nullptr;
    };
    const Observation* aperture = find("aperture");
    CHECK(aperture && aperture->value > 2.79 && aperture->value < 2.81);  // f/2.8
    CHECK(aperture && aperture->share > 0.559 && aperture->share < 0.561);  // 28 of 50
    const Observation* ends = find("zoom_ends");
    CHECK(ends && ends->subject == "Zoom 24-70");
    CHECK(ends && ends->share > 0.749 && ends->share < 0.751 && ends->shots == 40);  // 24 and 70 mm: 30 of 40
    CHECK(ends && ends->expected > 0.29 && ends->expected < 0.31);
    const Observation* season = find("season");
    CHECK(season && season->value == 7 && season->share > 0.599 && season->share < 0.601);  // July to September, 30 of 50
    CHECK(season && season->expected == 0.25);
    const Observation* weekend = find("weekend");
    CHECK(weekend && weekend->share > 0.599 && weekend->share < 0.601);  // the 30 Saturdays
    const Observation* camera = find("main_camera");
    CHECK(camera && camera->subject == "Cam A" && camera->value == 2 && camera->share > 0.799 && camera->share < 0.801);
    // The contexts of the shots: forty are filed under one, ten under none, and none is counted as a context.
    CHECK_EQ(q.contexts.rows.size(), std::size_t(1));
    CHECK_EQ(q.contexts.rows[0].label, std::string("Travel"));
    CHECK_EQ(q.contexts.rows[0].count, std::size_t(40));
    CHECK_EQ(q.contexts.absent, std::size_t(10));
    CHECK_EQ(q.subjects.known, std::size_t(0));

    // Two periods: 2022 with a 35 mm prime on Cam A in aperture priority, 2024 with a 70 mm zoom on Cam B in manual, more edited.
    {
        DatasetBuilder c;
        for (int i = 0; i < 40; ++i) {
            Photo a = shot("2022-05-04 10:00:00", "Cam A", "Prime 35", 35);
            a.aperture = Value<double>::known(2.0);
            a.iso = Value<double>::known(200);
            a.exposureProgram = Value<std::string>::known("aperture_priority");
            a.editedAny = Value<bool>::known(i < 4);  // 10%
            a.developed = Value<bool>::known(i < 8);  // 20%
            c.add(a);
        }
        for (int i = 0; i < 40; ++i) {
            Photo b2 = shot("2024-05-04 10:00:00", i < 30 ? "Cam B" : "Cam A", "Zoom 24-70", 70);
            b2.aperture = Value<double>::known(5.6);
            b2.iso = Value<double>::known(200);  // unchanged: not stated
            b2.exposureProgram = Value<std::string>::known("manual");
            b2.editedAny = Value<bool>::known(i < 20);  // 50%
            b2.developed = Value<bool>::known(i < 30);  // 75%
            c.add(b2);
        }
        for (int i = 0; i < 5; ++i) c.add(shot("2023-05-04 10:00:00", "Cam C", "Lens C", 50));   // too few to say anything
        const DatasetPtr two = c.build();
        const auto period = [&](int from, int to) {
            Filter f;
            f.yearFrom = from;
            f.yearTo = to;
            return profile(*two, select(*two, f));
        };
        const std::vector<ProfileChange> ch = compareProfiles(period(2022, 2022), period(2024, 2024));
        const auto get = [&](const char* kind) -> const ProfileChange* {
            for (const ProfileChange& x : ch)
                if (x.kind == kind) return &x;
            return nullptr;
        };
        CHECK(get("focal_length") && get("focal_length")->before == 35 && get("focal_length")->after == 70 && get("focal_length")->shotsBefore == 40);
        CHECK(get("aperture") && get("aperture")->before == 2.0 && get("aperture")->after == 5.6);
        CHECK(get("iso") == nullptr);   // 200 on both sides
        CHECK(get("main_camera") && get("main_camera")->subjectBefore == "Cam A" && get("main_camera")->subjectAfter == "Cam B");
        CHECK(get("main_lens") && get("main_lens")->subjectBefore == "Prime 35" && get("main_lens")->subjectAfter == "Zoom 24-70");
        CHECK(get("exposure_mode") && get("exposure_mode")->subjectBefore == "aperture_priority" && get("exposure_mode")->subjectAfter == "manual");
        CHECK(get("edited") && get("edited")->before > 0.099 && get("edited")->before < 0.101 && get("edited")->after == 0.5);
        CHECK(get("developed") && get("developed")->before > 0.199 && get("developed")->before < 0.201 && get("developed")->after == 0.75);
        // A side with too few shots says nothing, and two identical periods change nothing.
        CHECK(compareProfiles(period(2022, 2022), period(2023, 2023)).empty());
        CHECK(compareProfiles(period(2022, 2022), period(2022, 2022)).empty());
    }

    // One profile per context: "Work" is 40 shots on a 70 mm zoom at f/5.6, "Leisure" 40 on a 35 mm prime at f/2, and 10 shots
    // have no context, so the rest of each is the other one and the ten.
    {
        DatasetBuilder builder;
        for (int i = 0; i < 40; ++i) {
            Photo w = shot("2024-05-04 10:00:00", "Cam A", "Zoom 24-70", 70);
            w.aperture = Value<double>::known(5.6);
            w.context = Value<std::string>::known("Work");
            w.editedAny = Value<bool>::known(i < 30);   // 75%
            builder.add(w);
        }
        for (int i = 0; i < 40; ++i) {
            Photo l = shot("2024-06-04 10:00:00", "Cam A", "Prime 35", 35);
            l.aperture = Value<double>::known(2.0);
            l.context = Value<std::string>::known("Leisure");
            l.editedAny = Value<bool>::known(i < 4);    // 10%
            builder.add(l);
        }
        for (int i = 0; i < 10; ++i) builder.add(shot("2024-07-04 10:00:00", "Cam A", "Prime 35", 35));   // no context
        Photo unread = shot("2024-07-05 10:00:00", "Cam A", "Prime 35", 35);
        unread.context = Value<std::string>::unusable();
        builder.add(unread);
        const DatasetPtr d = builder.build();
        const ProfilesByContext r = profilesByContext(*d, selectAll(*d));
        CHECK_EQ(r.all.photos, std::size_t(91));
        CHECK_EQ(r.withContext, std::size_t(80));
        CHECK_EQ(r.withoutContext, std::size_t(10));
        CHECK_EQ(r.unreadableContext, std::size_t(1));
        CHECK_EQ(r.ambiguous, std::size_t(0));                      // no keyword rules were applied
        CHECK_EQ(r.contexts.size(), std::size_t(2));
        CHECK(r.contexts[0].context == "Leisure" && r.contexts[1].context == "Work");   // equal shots: name order
        CHECK_EQ(r.contexts[1].profile.shots, std::size_t(40));
        CHECK(r.contexts[1].profile.focalLength35.value && *r.contexts[1].profile.focalLength35.value == 70);
        const auto change = [](const ContextProfile& context, const char* kind) -> const ProfileChange* {
            for (const ProfileChange& x : context.againstRest)
                if (x.kind == kind) return &x;
            return nullptr;
        };
        // Work against everything else (the 40 leisure shots and the 11 without a readable context): the median focal length
        // moves from 35 to 70, the aperture from 2.8 (the ten, the eleven, and the leisure 2.0 shots) to 5.6.
        const ProfileChange* focal = change(r.contexts[1], "focal_length");
        CHECK(focal && focal->before == 35 && focal->after == 70 && focal->shotsAfter == 40 && focal->shotsBefore == 51);
        const ProfileChange* edited = change(r.contexts[1], "edited");
        CHECK(edited && edited->after == 0.75);
        // A selection with no context at all says so and gives no context profile.
        Selection none;
        for (std::uint32_t i = 80; i < 90; ++i) none.push_back(i);
        const ProfilesByContext nothing = profilesByContext(*d, none);
        CHECK(nothing.contexts.empty() && nothing.withContext == 0 && nothing.withoutContext == 10);
    }
    // Estimated focal lengths: a body with interchangeable lenses that agrees on one crop factor (2x) gives it to a shot that has a
    // focal length and no equivalent; a phone (factor 5.5) and a body with too few shots do not. Estimates are marked.
    {
        DatasetBuilder builder;
        for (int i = 0; i < 12; ++i) {
            Photo ph = shot("2024-01-01 10:00:00", "Body M", "Lens", 20 + i);
            ph.focalLength35 = Value<double>::known((20 + i) * 2);
            builder.add(ph);
        }
        Photo bare = shot("2024-01-02 10:00:00", "Body M", "Lens", 25);
        bare.focalLength35 = Value<double>::absent();
        builder.add(bare);
        Photo zero = shot("2024-01-02 10:00:00", "Body M", "Lens", 30);
        zero.focalLength35 = Value<double>::known(0);   // a 0 is no value: it is estimated like an absent one
        builder.add(zero);
        for (int i = 0; i < 12; ++i) {
            Photo ph = shot("2024-01-03 10:00:00", "Phone", "Phone", 4);
            ph.focalLength35 = Value<double>::known(22);
            builder.add(ph);
        }
        Photo phone = shot("2024-01-04 10:00:00", "Phone", "Phone", 2.5);
        phone.focalLength35 = Value<double>::absent();
        builder.add(phone);
        for (int i = 0; i < 3; ++i) {
            Photo ph = shot("2024-01-05 10:00:00", "Rare", "Lens", 50);
            ph.focalLength35 = Value<double>::known(100);
            builder.add(ph);
        }
        Photo rareShot = shot("2024-01-06 10:00:00", "Rare", "Lens", 50);
        rareShot.focalLength35 = Value<double>::absent();
        builder.add(rareShot);
        const DatasetPtr d = builder.build();
        CHECK(d->focalLength35.known(12) && d->focalLength35.value(12) == 50 && d->focalBasis.value(12) == 2);
        CHECK(d->focalLength35.known(13) && d->focalLength35.value(13) == 60 && d->focalBasis.value(13) == 2);
        CHECK(!d->focalLength35.known(26));          // the phone is never estimated
        CHECK(!d->focalLength35.known(30));          // three shots do not make a crop factor
        CHECK_EQ(d->focalBasis.value(0), 0);
        const Profile pr = profile(*d, selectAll(*d));
        CHECK_EQ(pr.focalEstimated, std::size_t(2));
        CHECK_EQ(pr.focalComputed, std::size_t(0));
        CHECK_EQ(pr.focalByCamera[0].label, std::string("Body M"));
        CHECK_EQ(pr.focalByCamera[0].estimated, std::size_t(2));
        CHECK_EQ(pr.focalByCamera[0].known, std::size_t(14));
        // A manual prime: no focal length written, the lens declares one; a zoom declares a range and gives nothing.
        Photo prime;
        prime.focalLength = Value<double>::known(0);
        applyShootingExtras(prime, R"({"LensInfo":"25 25 1.8 1.8"})");
        CHECK(prime.focalLength.isKnown() && prime.focalLength.value == 25 && prime.focalBasis == 2);
        Photo zoom;
        applyShootingExtras(zoom, R"({"LensInfo":"14 150 4 5.6"})");
        CHECK(!zoom.focalLength.isKnown() && zoom.focalBasis == 0);
        // The 35 mm equivalent that ExifTool computed: marked; the one the camera wrote is not.
        Photo computed;
        computed.focalLength35 = Value<double>::known(84);
        applyShootingExtras(computed, R"({"FocalLength35efl":84,"ScaleFactor35efl":2})");
        CHECK_EQ(computed.focalBasis, 1);
        Photo written;
        written.focalLength35 = Value<double>::known(84);
        applyShootingExtras(written, R"({"FocalLengthIn35mmFormat":84,"FocalLength35efl":84,"ScaleFactor35efl":2})");
        CHECK_EQ(written.focalBasis, 0);
    }
    // Gear: one row per lens, the ends of a zoom, the contexts that rely on it, a raw and its jpeg counted once.
    {
        DatasetBuilder gb;
        for (int i = 0; i < 40; ++i) {
            Photo shotOf = shot("2025-03-01 10:00:00", "Cam", "Zoom 24-70", i < 20 ? 70 : (i < 30 ? 24 : 40));
            if (i < 10) shotOf.context = Value<std::string>::known("Animals");
            gb.add(shotOf);
        }
        Photo prime = shot("2026-05-02 10:00:00", "Cam", "Prime 40", 40);
        prime.context = Value<std::string>::known("Animals");
        gb.add(prime);
        const DatasetPtr d = gb.build();
        const Gear g = gearOf(*d, select(*d, Filter{}));
        CHECK_EQ(g.shotsWithLens, 41u);
        CHECK_EQ(g.shotsWithContext, 11u);
        CHECK_EQ(g.lenses.size(), 2u);
        const LensReview& zoom = g.lenses[0];
        CHECK(zoom.zoom && zoom.shortest == 24 && zoom.longest == 70 && zoom.mostUsed == 70);
        CHECK(zoom.atLongest.value && *zoom.atLongest.value == 0.5 && *zoom.atShortest.value == 0.25);
        CHECK_EQ(zoom.lastMonth, std::string("2025-03"));
        CHECK_EQ(zoom.contexts.size(), 1u);
        CHECK(zoom.contexts[0].shots == 10 && zoom.contexts[0].contextShots == 11);
        const LensReview& one = g.lenses[1];
        CHECK(!one.zoom && !one.atLongest.value && one.lastYear == 2026);
    }

    return 0;
}

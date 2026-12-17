// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The crop the person made, from the sidecar to the figures: the readers (test_sidecars) give a share, the catalog keeps it per version, the dataset
// loads it (a crop in pixels with the frame of the image told by the raw tags), the engine derives the focal lengths the shot really frames.
#include <cmath>
#include <filesystem>
#include <string>

#include "check.h"
#include "testfiles.h"
#include "sillage/analysis.h"
#include "sillage/catalog.h"
#include "sillage/database.h"

using namespace sillage;
using namespace sillage::testing;
namespace fs = std::filesystem;

namespace {
bool near(double a, double b) { return std::fabs(a - b) < 0.001; }
}  // namespace

int main() {
    // 1. The dataset: a shot with a crop zooms, one without keeps its focal length, one with no focal length has none, the equivalent follows.
    {
        DatasetBuilder b;
        Photo cropped;                                   // 18.3 mm (28 mm equivalent), a crop that keeps 0.4196 of the frame: x 1.5436
        cropped.focalLength = Value<double>::known(18.3);
        cropped.focalLength35 = Value<double>::known(28.0);
        cropped.cropShare = Value<double>::known(0.4196);
        b.add(cropped);
        Photo whole = cropped;                           // a known "no crop"
        whole.cropShare = Value<double>::known(1.0);
        b.add(whole);
        Photo unknown = cropped;                         // no sidecar says
        unknown.cropShare = Value<double>::absent();
        b.add(unknown);
        Photo noFocal;                                   // a crop, but no focal length: nothing to zoom
        noFocal.cropShare = Value<double>::known(0.5);
        b.add(noFocal);
        Photo odd = cropped;                             // a share out of 0 to 1 is not used
        odd.cropShare = Value<double>::known(1.4);
        b.add(odd);
        const DatasetPtr ds = b.build();
        CHECK(ds->focalEffective.known(0) && near(ds->focalEffective.value(0), 18.3 / std::sqrt(0.4196)));
        CHECK(ds->focalEffective35.known(0) && near(ds->focalEffective35.value(0), 28.0 / std::sqrt(0.4196)));
        CHECK(ds->focalEffective.known(1) && ds->focalEffective.value(1) == 18.3);
        CHECK(ds->focalEffective.known(2) && ds->focalEffective.value(2) == 18.3);
        CHECK(!ds->focalEffective.known(3) && !ds->focalEffective35.known(3));
        CHECK(ds->cropShare.state(4) == State::Unusable && ds->focalEffective.value(4) == 18.3);

        // The analyses: the medians after the crop, how many shots have a known crop and how many are cropped.
        Selection all;
        for (std::uint32_t i = 0; i < ds->rows(); ++i) all.push_back(i);
        const Profile p = profile(*ds, all);
        CHECK(p.cropKnown == 3 && p.cropped == 2);   // the shot with no focal length counts: its crop is known
        CHECK(p.focalLength.known == 4 && p.focalLengthEffective.known == 4);
        const Selection onlyCropped = {0};
        CHECK(*measure(*ds, onlyCropped, Measure::MedianFocalLengthEffective).value > *measure(*ds, onlyCropped, Measure::MedianFocalLength).value);
        CHECK(near(*measure(*ds, all, Measure::MedianFocalLengthEffective).value, 18.3));   // three of the four shots have no crop
        CHECK(measure(*ds, all, Measure::MedianFocalLength35Effective).known == 4);
        const Counts hist = histogram(*ds, all, NumDim::FocalLengthEffective);
        std::size_t counted = 0;
        for (const CountRow& r : hist.rows) counted += r.count;
        CHECK(counted >= 1);
    }

    // 2. The catalog: the main version's crop, as shares or as pixels of the processed image (the frame from the raw tags of the file).
    {
        const fs::path dir = tempDir("sillage-crop-test-");
        std::string err;
        auto db = Database::open((dir / "c.db").string(), Database::Mode::ReadWrite, &err);
        CHECK(db != nullptr && db->migrate(&err));
        CHECK(db->exec("INSERT INTO folders (id, path, root_path, label, added_at, analytics_excluded) VALUES (1,'/p','/p',NULL,'2026-01-01',0)", &err));
        const std::string cols = "folder_id, path, directory, filename, size, mtime, first_seen_at, last_seen_at, last_indexed_at, state";
        const std::string tail = "'2026-01-01','2026-01-01','2026-01-01','present'";
        auto file = [&](int id, const char* raw) {
            return db->exec("INSERT INTO files (id, " + cols + ", taken_at, camera_model, focal_length, raw_exif) VALUES (" + std::to_string(id) +
                            ",1,'/p/" + std::to_string(id) + ".dng','/p','" + std::to_string(id) + ".dng',1000,5," + tail + ",'2024-06-15 14:23:01','GR III',18.3," + raw + ")", &err);
        };
        const char* dng = R"('{"DefaultCropSize":"6000 4000","ImageWidth":6112,"ImageHeight":4064}')";
        CHECK(file(1, dng));      // ART: pixels, the frame is needed
        CHECK(file(2, dng));      // darktable: shares
        CHECK(file(3, "NULL"));   // pixels but the file was read before level 6: no frame, no share
        CHECK(file(4, dng));      // a crop in the copy only: the main version says nothing
        CHECK(file(5, dng));      // no version row with a crop
        CHECK(db->exec("INSERT INTO library_files (file_id, fingerprint, versions, main_source) VALUES (1,'x',1,'art'),(2,'x',1,'darktable'),(3,'x',1,'art'),"
                       "(4,'x',2,'art'),(5,'x',1,'art')", &err));
        CHECK(db->exec("INSERT INTO library_versions (id, file_id, version, is_copy, labels, sources, crop_w, crop_h, crop_pixels) VALUES "
                       "(1,1,0,0,0,'{}',3183,3183,1), (2,2,0,0,0,'{}',0.809,0.82,0), (3,3,0,0,0,'{}',3183,3183,1), "
                       "(4,4,0,0,0,'{}',NULL,NULL,NULL), (5,4,1,1,0,'{}',0.5,0.5,0), (6,5,0,0,0,'{}',1,1,0)", &err));
        // A RAW with a JPEG twin: only the twin has a sidecar with a crop (ART on the JPEG: 4000 x 2250 of a 6000 x 4000 frame), and the RAW takes it.
        const std::string pair = "folder_id, directory, state, first_seen_at, last_seen_at, last_indexed_at, size, mtime";
        CHECK(db->exec("INSERT INTO files (id, " + pair + ", path, filename, extension, file_type, taken_at, camera_model, focal_length, raw_exif) VALUES "
                       "(6,1,'/q','present','2026-01-01','2026-01-01','2026-01-01',1,1,'/q/s.dng','s.dng','.dng','raw','2024-06-15 14:23:02','GR III',18.3,NULL),"
                       "(7,1,'/q','present','2026-01-01','2026-01-01','2026-01-01',1,1,'/q/s.jpg','s.jpg','.jpg','jpeg','2024-06-15 14:23:02','GR III',18.3,"
                       "'{\"ExifImageWidth\":6000,\"ExifImageHeight\":4000}')", &err));
        CHECK(db->exec("INSERT INTO library_files (file_id, fingerprint, versions, main_source) VALUES (6,'x',1,'art'),(7,'x',1,'art')", &err));
        CHECK(db->exec("INSERT INTO library_versions (id, file_id, version, is_copy, labels, sources, crop_w, crop_h, crop_pixels) VALUES "
                       "(7,6,0,0,0,'{}',NULL,NULL,NULL), (8,7,0,0,0,'{}',4000,2250,1)", &err));
        const LoadResult r = loadDataset(*db);
        CHECK(r.error.empty() && r.dataset);
        const Dataset& d = *r.dataset;
        CHECK_EQ(d.rows(), 7u);
        CHECK(d.cropShare.known(0) && near(d.cropShare.value(0), 3183.0 * 3183.0 / (6000.0 * 4000.0)));   // 0.4222
        CHECK(d.focalEffective.known(0) && near(d.focalEffective.value(0), 18.3 / std::sqrt(0.42214)));
        CHECK(d.cropShare.known(1) && near(d.cropShare.value(1), 0.809 * 0.82));
        CHECK(!d.cropShare.known(2));                       // no frame: unknown, never guessed
        CHECK(d.focalEffective.known(2) && d.focalEffective.value(2) == 18.3);
        CHECK(!d.cropShare.known(3));                       // the main version is the one read
        CHECK(d.cropShare.known(4) && d.cropShare.value(4) == 1.0);
        // Rows 5 and 6 are the pair, in the order of their dates then ids: the RAW (id 6) took the crop of its JPEG twin (id 7), and so did nobody else.
        CHECK(d.fileKind.known(5) && d.fileKind.text(5) == "raw+jpeg" && d.cropShare.known(5) && near(d.cropShare.value(5), 0.375));
        CHECK(d.fileKind.text(6) == "jpeg_of_pair" && d.cropShare.known(6) && near(d.cropShare.value(6), 0.375));
    }
    return TEST_RESULT();
}

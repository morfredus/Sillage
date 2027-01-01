// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The catalog database: migrations, refusal of a newer base, read-only opening, and the dataset read from a
// base filled by hand (what is kept, what is left out, the three states, the fingerprint).
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

#include "check.h"
#include "testfiles.h"
#include "sillage/analysis.h"
#include "sillage/catalog.h"
#include "sillage/database.h"

using namespace sillage::testing;

using namespace sillage;
namespace fs = std::filesystem;

int main() {
    const fs::path dir = tempDir("sillage-sqlite-test-");
    const std::string path = (dir / "photos.db").string();
    std::string err;

    // Migrations
    {
        auto db = Database::open(path, Database::Mode::ReadWrite, &err);
        CHECK(db != nullptr);
        CHECK_EQ(db->schemaVersion(), 0);
        CHECK(db->migrate(&err));
        CHECK_EQ(db->schemaVersion(), kSchemaVersion);
        CHECK(db->migrate(&err));   // already there: nothing to do, nothing replayed
        CHECK_EQ(db->schemaVersion(), kSchemaVersion);

        // folders: 1 watched, 2 left out of the analyses
        CHECK(db->exec("INSERT INTO folders (id, path, root_path, label, added_at, analytics_excluded) VALUES "
                       "(1, '/photos/a', '/photos', 'Album A', '2026-01-01', 0), (2, '/photos/b', '/photos', NULL, '2026-01-01', 1)", &err));
        const std::string cols = "folder_id, path, directory, filename, size, mtime, first_seen_at, last_seen_at, last_indexed_at";
        const std::string tail = "'2026-01-01','2026-01-01','2026-01-01'";
        auto file = [&](int id, int folder, const std::string& name, const std::string& state, const std::string& exif) {
            return db->exec("INSERT INTO files (id, " + cols + ", state, taken_at, camera_model, lens, focal_length, iso, latitude, longitude) VALUES (" +
                            std::to_string(id) + "," + std::to_string(folder) + ",'/photos/a/" + name + "','/photos/a','" + name + "',1000,5," + tail + ",'" + state + "'," + exif + ")", &err);
        };
        CHECK(file(1, 1, "DSC_0001.NEF", "present", "'2024-06-15 14:23:01','X-T5','XF35',35.0,400,48.85,2.35"));
        CHECK(file(2, 1, "DSC_0002.NEF", "present", "NULL,NULL,NULL,NULL,NULL,0.0,0.0"));                // nothing known, GPS without a fix
        CHECK(file(3, 1, "DSC_0003.NEF", "missing", "'2024-06-16 10:00:00','X-T5','XF35',35.0,400,NULL,NULL"));   // gone: left out
        CHECK(file(4, 2, "DSC_0004.NEF", "present", "'2024-06-17 10:00:00','X-T5','XF35',35.0,400,NULL,NULL"));  // folder excluded
        CHECK(file(5, 1, "DSC_0005.NEF", "present", "'not a date','X-T5','XF35',35.0,400,0.0,0.0"));            // unusable date, GPS without a fix
        // library of file 1: one version, labels and keywords known; sidecar position fills nothing (EXIF wins)
        CHECK(db->exec("INSERT INTO library_files (file_id, fingerprint, versions, main_source, gps_latitude, gps_longitude, gps_source) VALUES "
                       "(1,'x',2,'darktable',10.0,20.0,'darktable'), (2,'x',1,'xmp',11.0,21.0,'xmp')", &err));
        CHECK(db->exec("INSERT INTO library_versions (id, file_id, version, is_copy, rating, rejected, labels, edited, picked, sources) VALUES "
                       "(1,1,0,0,3,0,5,1,1,'{\"color_labels\":\"darktable\",\"keywords\":\"darktable\"}'), (2,1,1,1,5,0,0,0,0,'{}'), "
                       "(3,2,0,0,NULL,NULL,0,NULL,NULL,'{}')", &err));
        CHECK(db->exec("INSERT INTO library_keywords (version_id, keyword) VALUES (1,'Nature | Birds'), (1,'Alpha')", &err));
        CHECK(db->exec("INSERT INTO folder_contexts (directory, context, subject, status, indexed_at) VALUES ('/photos/a','TRAVEL','LANDSCAPE','ok','2026-01-01')", &err));
    }

    // Dataset
    {
        auto db = Database::open(path, Database::Mode::ReadOnly, &err);
        CHECK(db != nullptr);
        const LoadResult r = loadDataset(*db);
        CHECK(r.error.empty() && r.dataset);
        const Dataset& d = *r.dataset;
        CHECK_EQ(d.rows(), 3u);   // files 1, 2 and 5: missing and excluded ones are left out
        CHECK_EQ(r.paths.size(), d.rows());   // one path per row, in the order of the rows
        CHECK(r.paths.size() == 3 && r.paths[0] == "/photos/a/DSC_0001.NEF" && r.paths[1] == "/photos/a/DSC_0005.NEF" && r.paths[2] == "/photos/a/DSC_0002.NEF");
        // Order: chronological, unknown dates last (file 5's date is unusable but it is the third row by id)
        CHECK(d.takenAt.known(0));                                  // file 1
        CHECK_EQ(d.camera.text(0), std::string("X-T5"));
        CHECK(d.focalLength.known(0) && d.focalLength.value(0) == 35.0);
        CHECK(d.iso.known(0) && d.iso.value(0) == 400.0);
        CHECK(d.context.known(0) && d.context.text(0) == "TRAVEL" && d.subject.text(0) == "LANDSCAPE");
        CHECK(d.fingerprint.known(0));
        CHECK_EQ(d.fingerprint.value(0), fingerprintOf("DSC_0001.NEF", 1000, "2024-06-15 14:23:01"));
        CHECK(d.versions.known(0) && d.versions.value(0) == 2);
        CHECK_EQ(d.source.text(0), std::string("darktable"));
        CHECK(d.rating.value(0) == 3 && d.ratingMax.value(0) == 5);        // main version, and the best over versions
        CHECK(d.edited.known(0) && d.edited.value(0) && d.editedAny.value(0));
        CHECK(d.picked.known(0) && d.picked.value(0));
        CHECK(d.rejected.known(0) && !d.rejected.value(0));
        CHECK(d.colorLabels.known(0) && d.colorLabels.codes(0).size() == 2);   // labels mask 5 = red + green
        CHECK(d.keywords.known(0) && d.keywords.codes(0).size() == 2);
        CHECK(d.latitude.value(0) == 48.85 && d.gpsSource.text(0) == "file");   // the image's own position wins

        // file 2: nothing from the EXIF, a library row without the sidecar saying labels or keywords
        std::size_t second = 1;
        CHECK(d.takenAt.state(second) == State::Absent || d.takenAt.state(second) == State::Unusable);
        std::size_t absentRow = d.takenAt.state(1) == State::Absent ? 1 : 2, badRow = absentRow == 1 ? 2 : 1;
        CHECK(d.takenAt.state(absentRow) == State::Absent);
        CHECK(d.takenAt.state(badRow) == State::Unusable);              // a date that cannot be read is not "absent"
        CHECK(d.camera.state(absentRow) == State::Absent);
        CHECK(d.keywords.state(absentRow) == State::Absent);           // the sidecar did not carry keywords: unknown, not empty
        CHECK(d.colorLabels.state(absentRow) == State::Absent);
        CHECK(d.latitude.known(absentRow) && d.latitude.value(absentRow) == 11.0);   // no EXIF position: the sidecar's fills in
        CHECK_EQ(d.gpsSource.text(absentRow), std::string("xmp"));
        CHECK(d.latitude.state(badRow) == State::Absent);               // 0, 0 and no sidecar: no position
        CHECK_EQ(d.folderLabels.at(1), std::string("Album A"));
        CHECK_EQ(d.folderLabels.at(2), std::string("/photos/b"));          // no label: the path

        // Without the library and the position: those columns stay Absent.
        LoadOptions bare;
        bare.library = false;
        bare.gps = false;
        const LoadResult b = loadDataset(*db, bare);
        CHECK(b.dataset && b.dataset->rows() == 3u);
        CHECK(b.dataset->versions.state(0) == State::Absent && b.dataset->latitude.state(0) == State::Absent);

        // A read-only base cannot be written.
        std::string e2;
        CHECK(!db->exec("DELETE FROM files", &e2));
        CHECK(!db->migrate(&e2) || db->schemaVersion() == kSchemaVersion);
    }

    // A RAW takes the keywords of its JPEG twin: the pair is one shot, counted on the RAW
    {
        const std::string twins = (dir / "twins.db").string();
        auto db = Database::open(twins, Database::Mode::ReadWrite, &err);
        CHECK(db != nullptr && db->migrate(&err));
        CHECK(db->exec("INSERT INTO folders (id, path, root_path, added_at) VALUES (1, '/p', '/p', '2026-01-01')", &err));
        for (const char* row : {"1,1,'/p/a.orf','/p','a.orf','.orf','raw'", "2,1,'/p/a.jpg','/p','a.jpg','.jpg','jpeg'"})
            CHECK(db->exec(std::string("INSERT INTO files (id, folder_id, path, directory, filename, extension, file_type, size, mtime, state, "
                                       "first_seen_at, last_seen_at, last_indexed_at) VALUES (") + row + ",1,1,'present','x','x','x')", &err));
        CHECK(db->exec("INSERT INTO library_files (file_id, fingerprint, versions) VALUES (2,'x',1)", &err));
        CHECK(db->exec("INSERT INTO library_versions (id, file_id, version, is_copy, labels, sources) VALUES (1,2,0,0,0,'{\"keywords\":\"xmp\"}')", &err));
        CHECK(db->exec("INSERT INTO library_keywords (version_id, keyword) VALUES (1,'Disney')", &err));
        const LoadResult r = loadDataset(*db);
        CHECK(r.dataset && r.dataset->rows() == 2u);
        for (std::size_t i = 0; r.dataset && i < r.dataset->rows(); ++i)
            CHECK(r.dataset->keywords.known(i) && r.dataset->keywords.codes(i).size() == 1);
        // One shot, whichever of its two files a filter keeps.
        if (r.dataset) {
            CHECK_EQ(profile(*r.dataset, selectAll(*r.dataset)).shots, 1u);
            CHECK_EQ(profile(*r.dataset, {0u}).shots, 1u);
            CHECK_EQ(profile(*r.dataset, {1u}).shots, 1u);
        }
    }

    // A newer base is refused; an older one loads without the library and says so
    {
        auto db = Database::open(path, Database::Mode::ReadWrite, &err);
        CHECK(db->exec("PRAGMA user_version = 99", &err));
        std::string e;
        CHECK(!db->migrate(&e) && e.find("newer") != std::string::npos);
        CHECK(db->exec("PRAGMA user_version = 7", &err));
        const LoadResult old = loadDataset(*db);
        CHECK(old.dataset && !old.warnings.empty());
        CHECK(old.dataset->versions.state(0) == State::Absent);
    }
    CHECK(Database::open((dir / "missing" / "x.db").string(), Database::Mode::ReadOnly, &err) == nullptr && !err.empty());
    {
        auto empty = Database::open((dir / "empty.db").string(), Database::Mode::ReadWrite, &err);
        CHECK(!loadDataset(*empty).error.empty());   // no catalog in it
    }

    // A folder is the same folder under another case of its name on Windows only (Photos and photos are two on Linux)
    {
        auto db = Database::open((dir / "case.db").string(), Database::Mode::ReadWrite, &err);
        CHECK(db && db->migrate(&err));
        Catalog cat(*db);
        const int first = cat.addFolder("C:/Photos/2024", "C:/Photos", "", true, "t");
        CHECK(first > 0);
        const int again = cat.addFolder("C:/photos/2024", "C:/Photos", "", true, "t");
#ifdef _WIN32
        CHECK_EQ(again, first);
#else
        CHECK(again > 0 && again != first);
#endif
    }

    // A write that fails is counted, and never mistaken for a success: no stale row id comes back as the id of a new row
    {
        auto db = Database::open((dir / "refused.db").string(), Database::Mode::ReadWrite, &err);
        CHECK(db && db->migrate(&err));
        { Catalog cat(*db); CHECK(cat.addFolder("/p/a", "/p", "", true, "t") > 0); CHECK_EQ(cat.failedWrites(), 0); }
        auto ro = Database::open((dir / "refused.db").string(), Database::Mode::ReadOnly, &err);
        CHECK(ro != nullptr);
        Catalog cat(*ro);
        CHECK_EQ(cat.addFolder("/p/other", "/p", "", true, "t"), 0);   // the insert is refused: not the id of an earlier insert
        CHECK_EQ(cat.startRun("full", "test", "t"), 0);
        CHECK(cat.failedWrites() >= 2 && !cat.error().empty());
        cat.touchSeen(1, "t");
        CHECK(cat.failedWrites() >= 3);
        CHECK_EQ(cat.addFolder("/p/a", "/p", "", true, "t") > 0 ? 1 : 0, 1);   // an existing folder is still found without a write
    }

    // The make: a model is of one make, so an export that lost the make takes it from the other photos of the model, and the
    // name written by the camera ("NIKON CORPORATION") is the one a person reads ("Nikon")
    {
        auto db = Database::open((dir / "make.db").string(), Database::Mode::ReadWrite, &err);
        CHECK(db && db->migrate(&err));
        CHECK(db->exec("INSERT INTO folders (id, path, root_path, added_at) VALUES (1,'/p/a','/p','t')", &err));
        CHECK(db->exec("INSERT INTO files (id, folder_id, path, directory, filename, size, mtime, state, first_seen_at, last_seen_at, last_indexed_at, "
                       "make, camera_model) VALUES "
                       "(1,1,'/p/a/1.nef','/p/a','1.nef',1,1,'present','t','t','t','NIKON CORPORATION','NIKON D700'), "
                       "(2,1,'/p/a/2.jpg','/p/a','2.jpg',1,1,'present','t','t','t',NULL,'D700'), "
                       "(3,1,'/p/a/3.raf','/p/a','3.raf',1,1,'present','t','t','t','FUJIFILM','X-T3'), "
                       "(4,1,'/p/a/4.jpg','/p/a','4.jpg',1,1,'present','t','t','t',NULL,'Unseen Model'), "
                       "(5,1,'/p/a/5.jpg','/p/a','5.jpg',1,1,'present','t','t','t','SONY',NULL), "
                       "(6,1,'/p/a/6.jpg','/p/a','6.jpg',1,1,'present','t','t','t',NULL,NULL)", &err));
        CHECK(db->exec("INSERT INTO files (id, folder_id, path, directory, filename, size, mtime, state, first_seen_at, last_seen_at, last_indexed_at, "
                       "lens) VALUES "
                       "(7,1,'/p/a/7.nef','/p/a','7.nef',1,1,'present','t','t','t','AF-S Nikkor 24-70mm f/2.8G ED'), "
                       "(8,1,'/p/a/8.nef','/p/a','8.nef',1,1,'present','t','t','t','AF-S Nikkor 24-70mm f/2.8G ED'), "
                       "(9,1,'/p/a/9.jpg','/p/a','9.jpg',1,1,'present','t','t','t','AF-S NIKKOR 24.0-70.0 mm F/2.8G ED'), "
                       "(10,1,'/p/a/10.jpg','/p/a','10.jpg',1,1,'present','t','t','t','AF-S Nikkor 24-70mm f/2.8E ED')", &err));
        // one lens known by two names that no spelling joins (the lens ID of one program, the model of another) but one serial number
        CHECK(db->exec("INSERT INTO files (id, folder_id, path, directory, filename, size, mtime, state, first_seen_at, last_seen_at, last_indexed_at, "
                       "lens, raw_exif) VALUES "
                       "(11,1,'/p/a/11.nef','/p/a','11.nef',1,1,'present','t','t','t','Sigma 35mm F1.4 DG HSM | A','{\"LensSerialNumber\":\"12345678\"}'), "
                       "(12,1,'/p/a/12.nef','/p/a','12.nef',1,1,'present','t','t','t','Sigma 35mm F1.4 DG HSM | A','{\"LensSerialNumber\":\"12345678\"}'), "
                       "(13,1,'/p/a/13.nef','/p/a','13.nef',1,1,'present','t','t','t','Sigma Art 35','{\"LensSerialNumber\":\"12345678\"}'), "
                       "(14,1,'/p/a/14.nef','/p/a','14.nef',1,1,'present','t','t','t','Tamron 90mm Macro','{\"LensSerialNumber\":\"00000000\"}'), "
                       "(15,1,'/p/a/15.nef','/p/a','15.nef',1,1,'present','t','t','t','Other 50mm','{\"LensSerialNumber\":\"00000000\"}'), "
                       "(16,1,'/p/a/16.arw','/p/a','16.arw',1,1,'present','t','t','t','----','{\"LensID\":\"E-Mount, T-Mount, Other Lens or no lens\"}'), "
                       "(27,1,'/p/a/27.nef','/p/a','27.nef',1,1,'present','t','t','t','0mm f/0','{}'), "
                       "(28,1,'/p/a/28.jpg','/p/a','28.jpg',1,1,'present','t','t','t','Unknown 5-16mm','{}'), "
                       "(17,1,'/p/a/17.nef','/p/a','17.nef',1,1,'present','t','t','t','TAMRON AF 16-300mm F3.5-6.3 Di II VC PZD B016N','{\"LensID\":\"Tamron 16-300mm f/3.5-6.3 Di II VC PZD (B016)\"}'), "
                       "(18,1,'/p/a/18.nef','/p/a','18.nef',1,1,'present','t','t','t','Tamron 16-300mm f/3.5-6.3 Di II VC PZD (B016)','{\"LensID\":\"Tamron 16-300mm f/3.5-6.3 Di II VC PZD (B016)\"}'), "
                       "(19,1,'/p/a/19.nef','/p/a','19.nef',1,1,'present','t','t','t','Tamron 16-300mm f/3.5-6.3 Di II VC PZD (B016)','{\"LensID\":\"Tamron 16-300mm f/3.5-6.3 Di II VC PZD (B016)\"}'), "
                       "(20,1,'/p/a/20.jpg','/p/a','20.jpg',1,1,'present','t','t','t','Pixel 7 Pro back camera 6.81mm f/1.85','{}'), "
                       "(21,1,'/p/a/21.jpg','/p/a','21.jpg',1,1,'present','t','t','t','Pixel 7 Pro back camera 1.95mm f/2.2','{}'), "
                       "(22,1,'/p/a/22.jpg','/p/a','22.jpg',1,1,'present','t','t','t','Pixel 7 Pro front camera 2.0mm f/2.2','{}'), "
                       "(23,1,'/p/a/23.jpg','/p/a','23.jpg',1,1,'present','t','t','t','18.0-105.0 mm f/3.5-5.6','{\"LensID\":\"AF-S DX VR Zoom-Nikkor 18-105mm f/3.5-5.6G ED\"}'), "
                       "(24,1,'/p/a/24.jpg','/p/a','24.jpg',1,1,'present','t','t','t','18.0-105.0 mm f/3.5-5.6','{\"LensID\":\"AF-S DX VR Zoom-Nikkor 18-105mm f/3.5-5.6G ED\"}'), "
                       "(25,1,'/p/a/25.jpg','/p/a','25.jpg',1,1,'present','t','t','t','18.0-105.0 mm f/3.5-5.6','{\"LensID\":\"AF-S DX VR Zoom-Nikkor 18-105mm f/3.5-5.6G ED\"}'), "
                       "(26,1,'/p/a/26.nef','/p/a','26.nef',1,1,'present','t','t','t','AF-S DX VR Zoom-Nikkor 18-105mm f/3.5-5.6G ED','{\"LensID\":\"AF-S DX VR Zoom-Nikkor 18-105mm f/3.5-5.6G ED\"}')", &err));
        const LoadResult r = loadDataset(*db);
        CHECK(r.error.empty() && r.dataset);
        // The read level: a catalog that was never stamped is at level 1 (read before the level existed); it needs to be read
        // again only when photos are there and a later program reads more tags.
        {
            Catalog cat(*db);
            CHECK_EQ(cat.readLevel(), 1);
            CHECK(!cat.needsReread(1) && cat.needsReread(2));
            cat.setReadLevel(2);
            CHECK_EQ(cat.readLevel(), 2);
            CHECK(!cat.needsReread(2) && cat.needsReread(3));
        }
        const Dataset& d = *r.dataset;
        CHECK_EQ(d.rows(), 28u);
        // one lens in three spellings is one lens, shown as the most used spelling; the "E" version is another lens
        CHECK_EQ(d.lens.text(6), std::string("AF-S Nikkor 24-70mm f/2.8G ED"));
        CHECK_EQ(d.lens.text(8), std::string("AF-S Nikkor 24-70mm f/2.8G ED"));
        CHECK_EQ(d.lens.text(9), std::string("AF-S Nikkor 24-70mm f/2.8E ED"));
        CHECK_EQ(d.lens.text(10), std::string("Sigma 35mm F1.4 DG HSM | A"));                          // the same serial: one lens...
        CHECK_EQ(d.lens.text(12), std::string("Sigma 35mm F1.4 DG HSM | A"));
        CHECK(d.lens.text(13) != d.lens.text(14));                                                      // ...and a placeholder serial joins nothing
        CHECK(!d.lens.known(15));                                                                       // "----": no lens stated, not a lens
        CHECK(!d.lens.known(26));                                                                       // "0mm f/0": the same on a Nikon
        CHECK_EQ(d.lens.text(27), std::string("5-16mm"));                                               // a lens ExifTool cannot name
        CHECK_EQ(d.lens.text(16), d.lens.text(17));                                                     // a model and its lens ID are one lens
        CHECK_EQ(d.lens.text(17), std::string("Tamron 16-300mm f/3.5-6.3 Di II VC PZD (B016)"));        // under the most used of the two
        CHECK_EQ(d.lens.text(19), std::string("Pixel 7 Pro"));                                          // the cameras of a phone are one piece of equipment
        CHECK_EQ(d.lens.text(21), std::string("Pixel 7 Pro"));
        CHECK_EQ(d.lens.text(22), std::string("AF-S DX VR Zoom-Nikkor 18-105mm f/3.5-5.6G ED"));        // the full name wins over the more used short one
        CHECK_EQ(d.lens.dictionary().size(), 9u);                                                       // all undated: in the order of the files
        CHECK_EQ(d.camera.text(0), std::string("D700"));
        CHECK_EQ(d.camera.text(1), std::string("D700"));                              // one camera for the two spellings
        CHECK_EQ(d.make.text(0), std::string("Nikon"));
        CHECK_EQ(d.make.text(1), std::string("Nikon"));                               // the export lost its make: the model's is used
        CHECK_EQ(d.make.text(2), std::string("Fujifilm"));
        CHECK(d.make.state(3) == State::Absent);                                      // no photo of that model says its make
        CHECK_EQ(d.make.text(4), std::string("Sony"));                                // a make with no model: the make alone
        CHECK(d.camera.state(4) == State::Absent);
        CHECK(d.make.state(5) == State::Absent);
    }

    // Folders: listed, set aside softly, watched again
    {
        auto db = Database::open((dir / "folders.db").string(), Database::Mode::ReadWrite, &err);
        CHECK(db && db->migrate(&err));
        CHECK(db->exec("INSERT INTO folders (id, path, root_path, added_at) VALUES (1,'/p/a','/p','t'), (2,'/p/b','/p','t')", &err));
        CHECK(db->exec("INSERT INTO files (id, folder_id, path, directory, filename, size, mtime, state, first_seen_at, last_seen_at, last_indexed_at) VALUES "
                       "(1,1,'/p/a/1.jpg','/p/a','1.jpg',1,1,'present','t','t','t'), (2,1,'/p/a/2.jpg','/p/a','2.jpg',1,1,'present','t','t','t'), "
                       "(3,1,'/p/a/3.jpg','/p/a','3.jpg',1,1,'missing','t','t','t'), (4,2,'/p/b/4.jpg','/p/b','4.jpg',1,1,'present','t','t','t')", &err));
        Catalog cat(*db);
        std::vector<FolderInfo> all = cat.allFolders();
        CHECK_EQ(all.size(), 2u);
        CHECK(all[0].path == "/p/a" && all[0].photos == 2 && all[0].removedAt.empty());   // the missing file is not counted
        CHECK(all[1].path == "/p/b" && all[1].photos == 1);

        CHECK(cat.removeFolder(1, "2026-12-11 10:00:00"));
        all = cat.allFolders();
        CHECK(all[0].removedAt == "2026-12-11 10:00:00" && all[0].photos == 0);              // listed still, set aside, files not counted
        CHECK_EQ(cat.activeFolders().size(), 1u);                                           // a pass no longer reads it
        CHECK_EQ(loadDataset(*db).dataset->rows(), 1u);                                     // nor do the analyses
        CHECK(db->exec("SELECT 1 FROM files WHERE id = 1", &err));                          // nothing erased: the rows are still there

        cat.restoreFolder(1);
        CHECK(cat.allFolders()[0].removedAt.empty() && cat.activeFolders().size() == 2u);
        CHECK_EQ(cat.allFolders()[0].photos, 0);   // files stay "deleted" until a pass sees them again
        // Asking for a removed folder again is watching it again.
        CHECK(cat.removeFolder(2, "t2"));
        CHECK_EQ(cat.addFolder("/p/b", "/p", "", true, "t3"), 2);
        CHECK(cat.allFolders()[1].removedAt.empty());

        // Purge erases the removed folders only, with their contexts; delete erases any folder.
        CHECK(db->exec("INSERT INTO folder_contexts (directory, status, indexed_at) VALUES ('/p/a','ok','t'), ('/p/b','ok','t')", &err));
        CHECK(cat.removeFolder(1, "t4"));
        CHECK(cat.purgeRemovedFolders());
        CHECK_EQ(cat.allFolders().size(), 1u);
        CHECK(cat.knownFiles(1).empty() && cat.knownFiles(2).size() == 1u);
        CHECK(cat.knownContextMtimes().size() == 1u && cat.knownContextMtimes().count("/p/b") == 1u);
        CHECK(!cat.deleteFolder(0));
        CHECK(cat.deleteFolder(2));
        CHECK(cat.allFolders().empty() && cat.knownFiles(2).empty() && cat.knownContextMtimes().empty());
    }

    // Fingerprint: case-insensitive on accents, not on anything else
    CHECK_EQ(fingerprintOf("IMG_1.JPG", 5, "d"), fingerprintOf("img_1.jpg", 5, "d"));
    CHECK_EQ(fingerprintOf("\xC3\x89t\xC3\xA9.jpg", 5, "d"), fingerprintOf("\xC3\xA9t\xC3\xA9.jpg", 5, "d"));
    CHECK(fingerprintOf("a.jpg", 5, "d") != fingerprintOf("a.jpg", 6, "d"));

    std::error_code ec;
    fs::remove_all(dir, ec);
    return TEST_RESULT();
}

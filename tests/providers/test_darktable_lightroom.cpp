// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// darktable's library and a Lightroom Classic catalog as sources of the photo library: small bases made by hand with the
// tables and columns that are read, asked photo by photo, then a whole indexing pass (needs ExifTool; skipped without it).
// The darktable tables are those of a library made by darktable 4.6.1. The Lightroom ones are NOT taken from a real
// catalog: they are what other programs that read catalogs use (see sillage/lightroom.h).
#include <filesystem>
#include <string>
#include <vector>

#include <cmath>

#include "check.h"
#include "testfiles.h"
#include "sillage/catalog.h"
#include "sillage/darktablelib.h"
#include "sillage/database.h"
#include "sillage/exiftool_session.h"
#include "sillage/indexer.h"
#include "sillage/lightroom.h"
#include "sillage/scanner.h"

using namespace sillage;
using namespace sillage::testing;
namespace fs = std::filesystem;

namespace {

void run(Database& db, const std::string& sql) {
    std::string error;
    CHECK_MSG(db.exec(sql, &error), error);
}

std::unique_ptr<Database> create(const fs::path& path) {
    std::string error;
    auto db = Database::open(u8(path), Database::Mode::ReadWrite, &error);
    CHECK_MSG(db != nullptr, error);
    run(*db, "PRAGMA journal_mode = DELETE");  // as these programs leave their base once closed
    return db;
}

// `folder` is the full path of the film roll.
void makeDarktable(const fs::path& dir, const std::string& folder) {
    fs::create_directories(dir);
    auto data = create(dir / "data.db");
    run(*data, "CREATE TABLE tags (id INTEGER PRIMARY KEY, name VARCHAR, synonyms VARCHAR, flags INTEGER)");
    run(*data, "INSERT INTO tags VALUES (1, 'Places|Italy', NULL, NULL), (2, 'darktable|format|jpg', NULL, NULL)");
    auto db = create(dir / "library.db");
    run(*db, "CREATE TABLE film_rolls (id INTEGER PRIMARY KEY, access_timestamp INTEGER, folder VARCHAR(1024) NOT NULL)");
    run(*db, "CREATE TABLE images (id INTEGER PRIMARY KEY, film_id INTEGER, filename VARCHAR, flags INTEGER, version INTEGER, "
             "longitude REAL, latitude REAL, history_end INTEGER)");
    run(*db, "CREATE TABLE tagged_images (imgid INTEGER, tagid INTEGER, position INTEGER)");
    run(*db, "CREATE TABLE color_labels (imgid INTEGER, color INTEGER)");
    run(*db, "CREATE TABLE history (imgid INTEGER, num INTEGER, operation VARCHAR(256), op_params BLOB, enabled INTEGER)");
    run(*db, "CREATE TABLE history_hash (imgid INTEGER PRIMARY KEY, basic_hash BLOB, auto_hash BLOB, current_hash BLOB)");
    run(*db, "INSERT INTO film_rolls VALUES (1, 0, '" + folder + "')");
    // a.jpg: 3 stars (flags as darktable 4.6 wrote them), never developed. b.jpg: rejected, red and purple, cropped to the
    // middle quarter. Its duplicate: 2 stars, crop switched off.
    run(*db, "INSERT INTO images VALUES (1, 1, 'a.jpg', 1571, 0, 11.25, 43.5, 1), (2, 1, 'b.jpg', 1576, 0, NULL, NULL, 1), "
             "(3, 1, 'b.jpg', 1570, 1, NULL, NULL, 1)");
    // Two raws: c.nef opened in the darkroom (flag 512, a history), d.nef never opened.
    run(*db, "INSERT INTO images VALUES (4, 1, 'c.nef', 577, 0, NULL, NULL, 1), (5, 1, 'd.nef', 65, 0, NULL, NULL, 0)");
    run(*db, "INSERT INTO history VALUES (4, 0, 'exposure', X'01', 1)");
    run(*db, "INSERT INTO tagged_images VALUES (1, 1, 0), (1, 2, 1)");
    run(*db, "INSERT INTO color_labels VALUES (2, 0), (2, 4)");
    run(*db, "INSERT INTO history VALUES (1, 0, 'colorin', X'01', 1), "
             "(2, 0, 'crop', X'0000803E0000803E0000403F0000403FFFFFFFFFFFFFFFFF', 1), "
             "(3, 0, 'crop', X'0000803E0000803E0000403F0000403FFFFFFFFFFFFFFFFF', 0)");
    run(*db, "INSERT INTO history_hash VALUES (1, X'AA', NULL, X'AA'), (2, NULL, NULL, X'BB')");
}

// `root` is the root folder as Lightroom writes it: forward slashes and one at the end.
void makeLightroom(const fs::path& path, const std::string& root) {
    auto db = create(path);
    run(*db, "CREATE TABLE AgLibraryRootFolder (id_local INTEGER PRIMARY KEY, absolutePath TEXT)");
    run(*db, "CREATE TABLE AgLibraryFolder (id_local INTEGER PRIMARY KEY, pathFromRoot TEXT, rootFolder INTEGER)");
    run(*db, "CREATE TABLE AgLibraryFile (id_local INTEGER PRIMARY KEY, folder INTEGER, baseName TEXT, extension TEXT)");
    run(*db, "CREATE TABLE Adobe_images (id_local INTEGER PRIMARY KEY, rootFile INTEGER, rating, pick, colorLabels TEXT, masterImage INTEGER)");
    run(*db, "CREATE TABLE AgLibraryKeyword (id_local INTEGER PRIMARY KEY, parent INTEGER, name TEXT)");
    run(*db, "CREATE TABLE AgLibraryKeywordImage (id_local INTEGER PRIMARY KEY, image INTEGER, tag INTEGER)");
    run(*db, "CREATE TABLE AgHarvestedExifMetadata (image INTEGER, hasGPS INTEGER, gpsLatitude REAL, gpsLongitude REAL)");
    run(*db, "CREATE TABLE Adobe_imageDevelopSettings (image INTEGER, croppedWidth, croppedHeight, fileWidth, fileHeight)");
    run(*db, "INSERT INTO AgLibraryRootFolder VALUES (1, '" + root + "')");
    run(*db, "INSERT INTO AgLibraryFolder VALUES (1, '', 1)");
    run(*db, "INSERT INTO AgLibraryFile VALUES (1, 1, 'a', 'jpg'), (2, 1, 'b', 'jpg'), (3, 1, 'c', 'jpg')");
    // The virtual copy of a.jpg (12) is listed before its master (10) is reached by id order: the master must stay version 0.
    run(*db, "INSERT INTO Adobe_images VALUES (5, 1, 2.0, 0.0, 'Perso', 10), (10, 1, 4.0, 1.0, 'Rouge', NULL), "
             "(11, 2, NULL, -1.0, '', NULL), (13, 3, 0, 0, 'Blue', NULL)");
    run(*db, "INSERT INTO AgLibraryKeyword VALUES (1, NULL, NULL), (2, 1, 'Travel'), (3, 2, 'Italy')");
    run(*db, "INSERT INTO AgLibraryKeywordImage VALUES (1, 10, 3)");
    run(*db, "INSERT INTO AgHarvestedExifMetadata VALUES (10, 1, 43.5, 11.25), (11, 0, NULL, NULL)");
    run(*db, "INSERT INTO Adobe_imageDevelopSettings VALUES "
             "(10, 3000, 2000, 6000, 4000), (11, 5752, 3835, 6000, 4000), (13, 'uncropped', 'uncropped', NULL, NULL), "
             "(5, NULL, NULL, NULL, NULL)");
}

}  // namespace

int main() {
    const fs::path dir = tempDir("sillage-bases");
    const std::string photos = normalizedPath(u8(dir / "photos"));
    fs::create_directories(dir / "photos");
    std::string error;

    // 1. darktable.
    {
        makeDarktable(dir / "dt", photos);
        std::vector<std::string> warnings;
        auto lib = DarktableLibrary::open({u8(dir / "dt" / "library.db"), {}}, &error, &warnings);
        CHECK_MSG(lib != nullptr, error);
        CHECK(warnings.empty());
        CHECK_EQ(lib->photos(), std::size_t(4));

        const auto a = lib->read(photos + "/A.JPG");  // case does not matter
        CHECK_EQ(a.size(), std::size_t(1));
        CHECK_EQ(a[0].source, std::string("darktable-db"));
        CHECK(a[0].rating && *a[0].rating == 3);
        CHECK(a[0].rejected && !*a[0].rejected);
        CHECK(!a[0].picked);  // darktable has no such flag
        CHECK(a[0].hasKeywords && a[0].keywords == std::vector<std::string>{"Places | Italy"});  // its own tags are left out
        CHECK(a[0].latitude && *a[0].latitude == 43.5 && *a[0].longitude == 11.25);
        CHECK(a[0].edited && !*a[0].edited);
        // Developed: only a raw that darktable has opened. A jpeg and a raw never opened are a known "no".
        CHECK(a[0].developed && !*a[0].developed);
        const auto c = lib->read(photos + "/c.nef"), d = lib->read(photos + "/d.nef");
        CHECK(c.size() == 1 && c[0].developed && *c[0].developed);
        CHECK(d.size() == 1 && d[0].developed && !*d[0].developed);
        CHECK(a[0].crop && a[0].crop->isNone());

        const auto b = lib->read(photos + "/b.jpg");
        CHECK_EQ(b.size(), std::size_t(2));
        CHECK(b[0].version == 0 && !b[0].rating && b[0].rejected && *b[0].rejected);
        CHECK(b[0].labels == (LabelRed | LabelPurple));
        CHECK(b[0].edited && *b[0].edited);
        CHECK(b[0].crop && b[0].crop->w == 0.5 && b[0].crop->h == 0.5);
        CHECK(b[1].version == 1 && b[1].rating && *b[1].rating == 2);
        CHECK(!b[1].edited && b[1].crop && b[1].crop->isNone());

        // A folder that is not where the library says: said, then placed by the person.
        makeDarktable(dir / "moved", "/old/disk/photos");
        warnings.clear();
        auto lost = DarktableLibrary::open({u8(dir / "moved" / "library.db"), {}}, &error, &warnings);
        CHECK(lost && warnings.size() == 1 && lost->read(photos + "/a.jpg").empty());
        auto placed = DarktableLibrary::open({u8(dir / "moved" / "library.db"), {{"/old/disk", normalizedPath(u8(dir))}}}, &error);
        CHECK(placed && placed->read(photos + "/a.jpg").size() == 1);

        // darktable running: it holds its library. A half read would look like ratings removed, so nothing is read.
        {
            auto holder = Database::open(u8(dir / "dt" / "library.db"), Database::Mode::ReadWrite, &error);
            CHECK(holder != nullptr);
            run(*holder, "PRAGMA journal_mode = DELETE");
            run(*holder, "BEGIN EXCLUSIVE");
            CHECK(!DarktableLibrary::open({u8(dir / "dt" / "library.db"), {}}, &error));
            CHECK_MSG(error.find("in use: close darktable") != std::string::npos, error);
        }

        // Without data.db the rest is read, keywords stay unknown.
        fs::remove(dir / "moved" / "data.db");
        warnings.clear();
        auto bare = DarktableLibrary::open({u8(dir / "moved" / "library.db"), {{"/old/disk", normalizedPath(u8(dir))}}}, &error, &warnings);
        CHECK(bare && warnings.size() == 1 && !bare->read(photos + "/a.jpg")[0].hasKeywords);
    }

    // 2. Lightroom.
    {
        const fs::path catalog = dir / "Catalogue.lrcat";
        makeLightroom(catalog, photos + "/");
        std::vector<std::string> warnings;
        auto lib = LightroomLibrary::open({u8(catalog), {}}, &error, &warnings);
        CHECK_MSG(lib != nullptr, error);
        CHECK(warnings.empty());
        CHECK_EQ(lib->photos(), std::size_t(3));

        const auto a = lib->read(photos + "/a.jpg");
        CHECK_EQ(a.size(), std::size_t(2));
        CHECK_EQ(a[0].source, std::string("lightroom"));
        CHECK(a[0].version == 0 && a[0].rating && *a[0].rating == 4);
        CHECK(a[0].picked && *a[0].picked && a[0].rejected && !*a[0].rejected);
        CHECK(a[0].hasLabels && a[0].labels == LabelRed);  // a French label name
        CHECK(a[0].keywords == std::vector<std::string>{"Travel | Italy"});
        CHECK(a[0].latitude && *a[0].latitude == 43.5);
        CHECK(a[0].crop && a[0].crop->w == 0.5 && a[0].crop->h == 0.5);
        CHECK(!a[0].edited);
        CHECK(a[1].version == 1 && a[1].rating && *a[1].rating == 2 && !a[1].hasLabels);  // a label of a custom set

        const auto b = lib->read(photos + "/b.jpg");
        CHECK(b.size() == 1 && !b[0].rating && b[0].rejected && *b[0].rejected && !b[0].latitude);
        CHECK(b[0].crop && std::abs(b[0].crop->w - 5752.0 / 6000) < 1e-9 && std::abs(b[0].crop->h - 3835.0 / 4000) < 1e-9);
        CHECK(!a[1].crop);  // no size written: unknown
        const auto c = lib->read(photos + "/c.jpg");
        CHECK(c.size() == 1 && c[0].crop && c[0].crop->isNone());
        CHECK(!lib->read(photos + "/c.jpg")[0].rating);  // 0 stars is not rated
        CHECK(lib->read(photos + "/nowhere.jpg").empty());

        // A catalog whose optional tables are different: the images are still read, and it is said.
        const fs::path other = dir / "other-version.lrcat";
        makeLightroom(other, photos + "/");
        { auto db = create(other); run(*db, "DROP TABLE AgHarvestedExifMetadata"); }
        warnings.clear();
        auto partial = LightroomLibrary::open({u8(other), {}}, &error, &warnings);
        CHECK(partial && partial->photos() == 3 && warnings.size() == 1);

        CHECK(!LightroomLibrary::open({u8(dir / "dt" / "library.db"), {}}, &error) && error.find("not a Lightroom catalog") == 0);
        CHECK(!LightroomLibrary::open({u8(dir / "missing.lrcat"), {}}, &error));
        CHECK(!fs::exists(dir / "missing.lrcat"));  // read only: nothing is created
    }

    // 3. Picked as a catalog of Sillage: the message says which program it is from.
    for (const auto& [file, program] : {std::pair<fs::path, std::string>{dir / "dt" / "library.db", "darktable"},
                                        std::pair<fs::path, std::string>{dir / "Catalogue.lrcat", "Lightroom Classic"}}) {
        auto db = Database::open(u8(file), Database::Mode::ReadOnly, &error);
        CHECK(db != nullptr);
        CHECK(loadDataset(*db).error.find("this is a " + program + " library") == 0);
    }

    // 4. The fingerprint moves with what the base says of a photo.
    {
        ProviderRead r;
        r.source = "lightroom";
        const std::string before = sourceDigest(r);
        r.crop = CropKept{false, 0.5, 0.5};
        CHECK(sourceDigest(r) != before);
    }

    // 5. A whole pass: the values reach the catalog, and a change made in the base is read again.
    std::string why;
    if (ExifToolSession::probe(ExifSessionOptions().binary, &why)) {
        std::ofstream(dir / "photos" / "a.jpg", std::ios::binary) << jpegWith("X", "2024:05:01 10:00:00");
        std::ofstream(dir / "photos" / "b.jpg", std::ios::binary) << jpegWith("X", "2024:05:01 11:00:00");
        auto db = Database::open(u8(dir / "catalog.db"), Database::Mode::ReadWrite, &error);
        CHECK(db && db->migrate(&error));
        Catalog cat(*db);
        CHECK(cat.addFolder(photos, photos, "", true, "2024-05-02T00:00:00Z") > 0);
        IndexOptions opt;
        opt.roots = {photos};
        opt.lightroomCatalog = u8(dir / "Catalogue.lrcat");
        IndexResult done = runIndex(cat, opt);
        CHECK_MSG(done.state == "done", done.error);
        // The dataset is in date order: row 0 is a.jpg, the older of the two.
        const auto rating = [&] {
            const LoadResult loaded = loadDataset(*db);
            CHECK(loaded.dataset != nullptr);
            return loaded.dataset && loaded.dataset->rating.known(0) ? static_cast<int>(loaded.dataset->rating.value(0)) : -1;
        };
        CHECK_EQ(rating(), 4);
        { auto lr = create(dir / "Catalogue.lrcat"); run(*lr, "UPDATE Adobe_images SET rating = 1 WHERE id_local = 10"); }
        done = runIndex(cat, opt);
        CHECK_EQ(done.counts.updated, 1);
        CHECK_EQ(rating(), 1);

        opt.darktableDb = u8(dir / "nowhere" / "library.db");
        done = runIndex(cat, opt);
        CHECK(done.error.find("darktable library: ") == 0);  // the pass does not start: nothing is erased
        CHECK_EQ(rating(), 1);
    }

    std::error_code ec; fs::remove_all(dir, ec);
    return sillage_test::failures() == 0 ? 0 : 1;
}

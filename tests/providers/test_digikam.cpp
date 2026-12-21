// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// digiKam's own base as a source of the library: a small base made by hand with the tables digiKam uses (DBVersion 17), read
// photo by photo, then merged with a sidecar through a whole indexing pass.
#include <filesystem>
#include <fstream>
#include <string>

#include "check.h"
#include "testfiles.h"
#include "sillage/catalog.h"
#include "sillage/database.h"
#include "sillage/digikam.h"
#include "sillage/indexer.h"
#include "sillage/scanner.h"

using namespace sillage;
using namespace sillage::testing;
namespace fs = std::filesystem;

namespace {
// The tables and columns digiKam 8 uses, only the ones that are read.
void makeBase(const std::string& path, const std::string& collection, const std::string& identifier = "volumeid:?uuid=x") {
    std::string error;
    auto db = Database::open(path, Database::Mode::ReadWrite, &error);
    CHECK(db != nullptr);
    const char* schema[] = {
        "CREATE TABLE AlbumRoots (id INTEGER PRIMARY KEY, label TEXT, status INTEGER, type INTEGER, identifier TEXT, specificPath TEXT, caseSensitivity INTEGER)",
        "CREATE TABLE Albums (id INTEGER PRIMARY KEY, albumRoot INTEGER, relativePath TEXT, date DATE, caption TEXT, collection TEXT, icon INTEGER)",
        "CREATE TABLE Images (id INTEGER PRIMARY KEY, album INTEGER, name TEXT, status INTEGER, category INTEGER, modificationDate DATETIME, fileSize INTEGER, uniqueHash TEXT)",
        "CREATE TABLE ImageInformation (imageid INTEGER PRIMARY KEY, rating INTEGER, creationDate DATETIME)",
        "CREATE TABLE ImagePositions (imageid INTEGER PRIMARY KEY, latitudeNumber REAL, longitudeNumber REAL)",
        "CREATE TABLE Tags (id INTEGER PRIMARY KEY, pid INTEGER, name TEXT)",
        "CREATE TABLE TagProperties (tagid INTEGER, property TEXT, value TEXT)",
        "CREATE TABLE ImageTags (imageid INTEGER, tagid INTEGER)",
    };
    for (const char* s : schema) CHECK_MSG(db->exec(s, &error), error);
    const std::string sql[] = {
        "INSERT INTO AlbumRoots VALUES (1, 'photos', 0, 1, '" + identifier + "', '" + collection + "', 1)",
        "INSERT INTO Albums VALUES (1, 1, '/', NULL, NULL, NULL, NULL), (2, 1, '/2016', NULL, NULL, NULL, NULL)",
        // 1: rated 4, red, accepted, in the tree Travel/Italy, at a position. 2: rejected, no stars (-1), no tag.
        // 3: in the trash (status 3): not part of the library. 4: a named person (a keyword, as in the XMP digiKam writes) and an
        // unnamed face (not a keyword).
        "INSERT INTO Images VALUES (1, 2, 'a.jpg', 1, 1, NULL, 1, 'h1'), (2, 2, 'b.jpg', 1, 1, NULL, 1, 'h2'), "
        "(3, 2, 'c.jpg', 3, 1, NULL, 1, 'h3'), (4, 1, 'd.jpg', 1, 1, NULL, 1, 'h4')",
        "INSERT INTO ImageInformation VALUES (1, 4, NULL), (2, -1, NULL), (3, 5, NULL), (4, 0, NULL)",
        "INSERT INTO ImagePositions VALUES (1, 43.5, 11.25)",
        "INSERT INTO Tags VALUES (1, 0, '_Digikam_Internal_Tags_'), (2, 1, 'Color Label Red'), (3, 1, 'Pick Label Rejected'), (4, 1, 'Pick Label Accepted'), "
        "(5, 1, 'Color Label Orange'), (10, 0, 'Travel'), (11, 10, 'Italy'), (12, 0, 'People'), (13, 12, 'Anna'), (14, 12, 'unknown')",
        "INSERT INTO TagProperties VALUES (1, 'internalTag', '1'), (2, 'internalTag', '1'), (3, 'internalTag', '1'), (4, 'internalTag', '1'), "
        "(5, 'internalTag', '1'), (13, 'person', 'Anna'), (14, 'unknownPerson', '')",
        "INSERT INTO ImageTags VALUES (1, 2), (1, 4), (1, 11), (1, 5), (2, 3), (4, 13), (4, 14)",
    };
    for (const std::string& s : sql) CHECK_MSG(db->exec(s, &error), error);
}
}  // namespace

int main() {
    const fs::path dir = tempDir("sillage-digikam");
    const std::string collection = normalizedPath((dir / "collection").string());
    fs::create_directories(dir / "collection" / "2016");

    // 0. A digiKam base picked as a catalog: the message names digiKam and says where it goes; any other empty base is just "not a catalog".
    {
        const std::string base = (dir / "as-catalog.db").string();
        makeBase(base, collection);
        std::string error;
        auto db = Database::open(base, Database::Mode::ReadOnly, &error);
        CHECK_MSG(db != nullptr, error);
        const LoadResult r = loadDataset(*db);
        CHECK(!r.dataset);
        CHECK(r.error.find("digiKam database") != std::string::npos);
        const std::string other = (dir / "other.db").string();
        { auto o = Database::open(other, Database::Mode::ReadWrite, &error); CHECK(o != nullptr); CHECK(o->exec("CREATE TABLE t (x)", &error)); }
        auto odb = Database::open(other, Database::Mode::ReadOnly, &error);
        CHECK(odb != nullptr);
        CHECK(loadDataset(*odb).error.find("digiKam") == std::string::npos);
    }

    // 1. Reading: ratings, labels, pick, keywords as a tree, position, what is left out.
    {
        const std::string base = (dir / "digikam4.db").string();
        makeBase(base, collection);
        std::string error;
        std::vector<std::string> warnings;
        auto lib = DigikamLibrary::open({base, {}, {}}, &error, &warnings);
        CHECK_MSG(lib != nullptr, error);
        CHECK(warnings.empty());
        CHECK_EQ(lib->photos(), std::size_t(3));  // the trashed one is not counted

        const ProviderRead a = lib->read(collection + "/2016/a.jpg");
        CHECK_EQ(a.source, std::string("digikam"));
        CHECK(a.rating && *a.rating == 4);
        CHECK(a.hasLabels && a.labels == LabelRed);  // orange has no place in the engine's colors
        CHECK(a.picked && *a.picked);
        CHECK(a.rejected && !*a.rejected);
        CHECK(a.hasKeywords && a.keywords == std::vector<std::string>{"Travel | Italy"});
        CHECK(a.latitude && *a.latitude == 43.5 && *a.longitude == 11.25);

        const ProviderRead b = lib->read(collection + "/2016/B.JPG");  // case does not matter
        CHECK(b.source == "digikam" && !b.rating);                     // -1 is not rated
        CHECK(b.rejected && *b.rejected && b.picked && !*b.picked);
        CHECK(b.hasLabels && b.labels == 0 && b.hasKeywords && b.keywords.empty());

        CHECK(lib->read(collection + "/2016/c.jpg").source.empty());  // in the trash
        const ProviderRead d = lib->read(collection + "/d.jpg");      // a root-level photo; 0 stars is not rated
        CHECK(d.source == "digikam" && !d.rating && !d.rejected);
        CHECK(d.keywords == std::vector<std::string>{"People | Anna"});  // a named person is a keyword, an unnamed face is not
        CHECK(lib->read(collection + "/nowhere.jpg").source.empty());

        // A collection that is nowhere on this machine is said, not guessed.
        const std::string lost = (dir / "lost.db").string();
        makeBase(lost, "/this/collection/does/not/exist");
        warnings.clear();
        auto none = DigikamLibrary::open({lost, {}, {}}, &error, &warnings);
        CHECK(none != nullptr && none->photos() == 0 && warnings.size() == 1);
        // ...unless the person places it.
        auto placed = DigikamLibrary::open({lost, {{"/this/collection/does/not/exist", collection}}, {}}, &error, nullptr);
        CHECK(placed && placed->photos() == 3);

        // A collection on another disk: digiKam wrote `/SillagePhotos` relative to a USB stick or a share, which is mounted somewhere else here.
        fs::create_directories(dir / "media" / "usb" / "SillagePhotos");
        fs::create_directories(dir / "share" / "SillagePhotos");
        const std::string usb = (dir / "usb.db").string();
        makeBase(usb, "/SillagePhotos");
        warnings.clear();
        DigikamOptions onUsb{usb, {}, {u8(dir / "media")}};  // the mounted disks are under `media`
        auto stick = DigikamLibrary::open(onUsb, &error, &warnings);
        CHECK(stick && stick->photos() == 3 && warnings.empty());
        CHECK(!stick->read(u8(dir / "media" / "usb" / "SillagePhotos") + "/2016/a.jpg").source.empty());
        const std::string nas = (dir / "nas.db").string();
        std::string mount = u8(dir / "share"), encoded;     // the identifier of a share names its mount point, percent-encoded
        for (const char c : mount) encoded += (c == '/' || c == ':') ? (c == '/' ? "%2F" : "%3A") : std::string(1, c);
        makeBase(nas, "/SillagePhotos", "networkshareid:?mountpath=" + encoded);
        auto share = DigikamLibrary::open({nas, {}, {u8(dir / "nowhere")}}, &error, &warnings);  // no mounted disk to try: the identifier is enough
        CHECK(share && share->photos() == 3);
        CHECK(!share->read(mount + "/SillagePhotos/2016/a.jpg").source.empty());

        // Not a digiKam base.
        { std::ofstream(dir / "other.db") << "not sqlite"; }
        CHECK(DigikamLibrary::open({(dir / "other.db").string(), {}, {}}, &error) == nullptr && !error.empty());
        CHECK(DigikamLibrary::open({(dir / "missing.db").string(), {}, {}}, &error) == nullptr);
    }

    // 2. The fingerprint moves when digiKam's data for the photo does.
    {
        ProviderRead r;
        r.source = "digikam";
        r.rating = 3;
        const std::string one = digikamDigest(r);
        r.rating = 4;
        CHECK(digikamDigest(r) != one);
        CHECK(digikamDigest(ProviderRead()).empty());
        CHECK(libraryFingerprint({}, {"digikam"}, "", one) != libraryFingerprint({}, {"digikam"}, "", digikamDigest(r)));
        CHECK(libraryFingerprint({}, {"xmp"}, "", "") == libraryFingerprint({}, {"xmp"}));
    }

    std::error_code ec; fs::remove_all(dir, ec);
    return sillage_test::failures() == 0 ? 0 : 1;
}

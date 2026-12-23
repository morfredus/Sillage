// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// An indexing pass end to end: a tree of tiny JPEG files and sidecars, a catalog, ExifTool. First pass,
// idempotence, a changed file, a vanished one, a vanished source, full mode, the library off. Skipped
// (success) when ExifTool is not installed.
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

#include "../../index/src/sha1.h"
#include "check.h"
#include "testfiles.h"
#include "sillage/analysis.h"
#include "sillage/indexer.h"

using namespace sillage;
using namespace sillage::testing;
namespace fs = std::filesystem;

namespace {
const char* kXmp =
    "<x:xmpmeta xmlns:x=\"adobe:ns:meta/\"><rdf:RDF xmlns:rdf=\"http://www.w3.org/1999/02/22-rdf-syntax-ns#\">"
    "<rdf:Description xmlns:xmp=\"http://ns.adobe.com/xap/1.0/\" xmp:Rating=\"3\"/></rdf:RDF></x:xmpmeta>";

std::string g(const fs::path& p) { return p.generic_u8string(); }
}  // namespace

int main() {
    // The digest morfPhoto stores must be the standard SHA-1.
    CHECK_EQ(detail::sha1Hex(""), std::string("da39a3ee5e6b4b0d3255bfef95601890afd80709"));
    CHECK_EQ(detail::sha1Hex("abc"), std::string("a9993e364706816aba3e25717850c26c9cd0d89d"));
    CHECK_EQ(detail::sha1Hex("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq"),
             std::string("84983e441c3bd26ebaae4aa1f95129e5e54670f1"));
    // The library digest depends on the providers in use and on each sidecar's name, size and date.
    SidecarRef a, b;
    a.name = "x.xmp"; a.size = 10; a.mtime = 5;
    b.name = "y.xmp"; b.size = 11; b.mtime = 6;
    CHECK_EQ(libraryFingerprint({a, b}, {"xmp"}), libraryFingerprint({b, a}, {"xmp"}));   // order of the sidecars does not matter
    CHECK(libraryFingerprint({a}, {"xmp"}) != libraryFingerprint({a}, {"xmp", "dxo"}));  // nor does a new provider go unnoticed
    CHECK(libraryFingerprint({a}, {"xmp"}) != libraryFingerprint({b}, {"xmp"}));
    // The rule that settles a disagreement between sidecars is part of it: changing the rule makes the next pass read them again.
    CHECK_EQ(libraryFingerprint({a}, {"xmp"}), libraryFingerprint({a}, {"xmp"}, ""));
    CHECK(libraryFingerprint({a}, {"xmp"}) != libraryFingerprint({a}, {"xmp"}, "dxo"));
    CHECK(libraryFingerprint({a}, {"xmp"}, "dxo") != libraryFingerprint({a}, {"xmp"}, "xmp"));

    const char* env = std::getenv("SILLAGE_EXIFTOOL");
    const std::string binary = env && *env ? env : "exiftool";
    std::string detailText;
    if (!ExifToolSession::probe(binary, &detailText)) {
        std::cout << "SKIP: ExifTool not available (" << detailText << ")\n";
        return 0;
    }

    const fs::path root = tempDir("sillage-index-test-");
    fs::create_directories(root / "A" / "sub");
    writeFile(root / "A" / "one.jpg", jpegWith("Cam A", "2024:06:15 14:23:01"));
    writeFile(root / "A" / "two.jpg", jpegWith("Cam B", "2023:01:02 10:00:00"));
    writeFile(root / "A" / "one.jpg.xmp", kXmp);
    writeFile(root / "A" / "sub" / "three.jpg", jpegWith("Cam C", "2022:12:31 23:59:59"));
    writeFile(root / "A" / "notes.txt", "not an image");
    writeFile(root / "A" / ".morfphoto.json", R"({"schema":2,"context":"DECOUVERTE","subject":"PAYSAGE","motif":"Coast"})");
    writeFile(root / "A" / "sub" / ".morfphoto.json", "{ broken");
    fs::create_directories(root / "B");
    writeFile(root / "B" / "keep.jpg", jpegWith("Cam K", "2021:05:05 05:05:05"));

    std::string err;
    const std::string dbPath = g(root / "catalog.db");
    auto db = Database::open(dbPath, Database::Mode::ReadWrite, &err);
    CHECK(db != nullptr && db->migrate(&err));
    Catalog cat(*db);
    const int folderA = cat.addFolder(g(root / "A"), g(root), "", true, "2026-01-01T00:00:00Z");
    CHECK(folderA > 0);
    CHECK_EQ(cat.addFolder(g(root / "A"), g(root), "", true, "x"), folderA);   // the same path: the same folder

    IndexOptions opt;
    opt.roots = {g(root)};
    opt.providers = {"darktable", "xmp"};
    opt.exif.binary = binary;
    int lastDone = 0;
    std::int64_t lastSeen = -1;
    // The progress of the pass: it lists every folder first (total unknown), then reads with an exact total that never moves.
    int countingReports = 0, indexingReports = 0;
    bool totalMoved = false, folderOverrun = false, seenBackwards = false;
    std::int64_t firstTotal = -2;
    opt.progress = [&](const IndexProgress& p) {
        if (p.phase == "counting") {
            ++countingReports;
            if (p.filesTotal != -1 || p.filesTotalFinal) totalMoved = true;
        } else {
            ++indexingReports;
            if (firstTotal == -2) {
                firstTotal = p.filesTotal;
                if (!p.filesTotalFinal) totalMoved = true;
            }
            if (p.filesTotal != firstTotal) totalMoved = true;
            if (p.folderFilesSeen > p.folderFilesTotal) folderOverrun = true;
        }
        if (p.filesSeen < lastSeen) seenBackwards = true;
        lastDone = p.foldersDone;
        lastSeen = p.filesSeen;
    };

    // First pass
    IndexResult r = runIndex(cat, opt);
    CHECK(r.error.empty() && r.state == "done");
    CHECK_EQ(r.counts.seen, 3);
    CHECK_EQ(r.counts.created, 3);
    CHECK_EQ(r.counts.errors, 1);   // the broken context file of A/sub; every photo itself was read
    CHECK_EQ(lastDone, 1);
    CHECK_EQ(lastSeen, 3);
    CHECK(countingReports >= 2 && indexingReports >= 3);
    CHECK_EQ(firstTotal, 3);
    CHECK(!totalMoved && !folderOverrun && !seenBackwards);
    // The first pass of an empty catalog read every photo at the current level: nothing to read again, until a later version
    // reads more tags (a level above this one).
    CHECK_EQ(cat.readLevel(), kReadLevel);
    CHECK(!cat.needsReread());
    CHECK(cat.needsReread(kReadLevel + 1));
    {
        const LoadResult l = loadDataset(*db);
        CHECK(l.dataset && l.dataset->rows() == 3u);
        const Dataset& d = *l.dataset;
        // Chronological: 2022 (three), 2023 (two), 2024 (one).
        CHECK_EQ(d.camera.text(0), std::string("Cam C"));
        CHECK_EQ(d.camera.text(2), std::string("Cam A"));
        CHECK(d.rating.known(2) && d.rating.value(2) == 3);   // the sidecar's rating, read in the same pass
        CHECK(!d.rating.known(0));                            // no sidecar: not known, not zero
    }

    // The context file is read for the folder that holds it, an invalid one is reported, and a folder without one has none.
    {
        const LoadResult l = loadDataset(*db);
        const Dataset& d = *l.dataset;
        int withContext = 0, without = 0;
        for (std::size_t i = 0; i < d.rows(); ++i) {
            if (d.context.known(i)) {
                ++withContext;
                CHECK_EQ(d.context.text(i), std::string("DECOUVERTE"));
                CHECK_EQ(d.subject.text(i), std::string("PAYSAGE"));
            } else {
                ++without;
            }
        }
        CHECK_EQ(withContext, 2);   // one.jpg and two.jpg, in A
        CHECK_EQ(without, 1);       // three.jpg, in A/sub, whose context file is invalid
    }

    // Second pass, nothing changed: nothing is read again
    r = runIndex(cat, opt);
    CHECK(r.state == "done" && r.counts.seen == 3 && r.counts.created == 0 && r.counts.updated == 0 && r.counts.missing == 0);

    // Only a sidecar changes: the photo is not read again, its sidecar is, and the pass says that one photo was updated
    {
        std::string five = kXmp;
        five.replace(five.find("\"3\""), 3, "\"5\"");
        writeFile(root / "A" / "one.jpg.xmp", five);
        fs::last_write_time(root / "A" / "one.jpg.xmp", fs::file_time_type::clock::now() + std::chrono::seconds(20));
        r = runIndex(cat, opt);
        CHECK(r.counts.created == 0 && r.counts.updated == 1 && r.counts.missing == 0);
        const LoadResult l = loadDataset(*db);
        CHECK(l.dataset && l.dataset->rating.known(2) && l.dataset->rating.value(2) == 5);   // the new stars
        r = runIndex(cat, opt);
        CHECK(r.counts.updated == 0);   // and the next pass finds nothing to do
    }

    // A context file that changes is read again, and one that is removed is forgotten
    // The file is told apart by its date in whole seconds, so the rewrite is dated a little later, as a real edit would be.
    writeFile(root / "A" / ".morfphoto.json", R"({"schema":2,"context":"LIBRE","subject":"DETAIL"})");
    fs::last_write_time(root / "A" / ".morfphoto.json", fs::file_time_type::clock::now() + std::chrono::seconds(30));
    r = runIndex(cat, opt);
    CHECK(r.counts.created == 0 && r.counts.updated == 0);
    {
        const LoadResult loaded = loadDataset(*db);   // kept: the dataset lives as long as this result
        const Dataset& d = *loaded.dataset;
        bool libre = false;
        for (std::size_t i = 0; i < d.rows(); ++i) libre = libre || (d.context.known(i) && d.context.text(i) == "LIBRE");
        CHECK(libre);
    }
    fs::remove(root / "A" / ".morfphoto.json");
    r = runIndex(cat, opt);
    {
        const LoadResult loaded = loadDataset(*db);   // kept: the dataset lives as long as this result
        const Dataset& d = *loaded.dataset;
        for (std::size_t i = 0; i < d.rows(); ++i) CHECK(!d.context.known(i));
    }
    writeFile(root / "A" / ".morfphoto.json", R"({"schema":2,"context":"DECOUVERTE","subject":"PAYSAGE","motif":"Coast"})");
    fs::last_write_time(root / "A" / ".morfphoto.json", fs::file_time_type::clock::now() + std::chrono::seconds(60));
    r = runIndex(cat, opt);

    // A changed file is read again
    writeFile(root / "A" / "two.jpg", jpegWith("Camera Bee", "2023:01:02 10:00:00"));
    r = runIndex(cat, opt);
    CHECK(r.counts.updated == 1 && r.counts.created == 0);
    {
        const LoadResult l = loadDataset(*db);
        bool found = false;
        for (std::size_t i = 0; i < l.dataset->rows(); ++i) found = found || (l.dataset->camera.known(i) && l.dataset->camera.text(i) == "Camera Bee");
        CHECK(found);
    }

    // A vanished file is marked gone, and leaves the analyses
    fs::remove(root / "A" / "sub" / "three.jpg");
    r = runIndex(cat, opt);
    CHECK(r.state == "done" && r.counts.missing == 1 && r.counts.seen == 2);
    CHECK_EQ(loadDataset(*db).dataset->rows(), 2u);
    // ... and comes back when it is back
    // A file is told apart by size and date in whole seconds: the new one is dated later, as a real return would be.
    writeFile(root / "A" / "sub" / "three.jpg", jpegWith("Cam C", "2022:12:31 23:59:59"));
    fs::last_write_time(root / "A" / "sub" / "three.jpg", fs::file_time_type::clock::now() + std::chrono::seconds(90));
    r = runIndex(cat, opt);
    CHECK(r.counts.updated == 1 && r.counts.missing == 0);
    CHECK_EQ(loadDataset(*db).dataset->rows(), 3u);

    // Full mode reads everything again
    IndexOptions full = opt;
    full.full = true;
    r = runIndex(cat, full);
    CHECK(r.counts.updated == 3 && r.counts.created == 0);
    // ... the photos, not the sidecars that did not move: the same name, size and date are the same sidecar, and on a network
    // share each one costs a round trip. Here one sidecar changes its content without changing size or date (a test device only).
    {
        const fs::path x = root / "A" / "one.jpg.xmp";
        const auto ratingOf = [&](int* rated) {
            const LoadResult l = loadDataset(*db);
            *rated = -1;
            for (std::size_t i = 0; i < l.dataset->rows(); ++i)
                if (l.dataset->rating.known(i)) *rated = static_cast<int>(l.dataset->rating.value(i));
        };
        int before = 0, after = 0;
        ratingOf(&before);
        const auto when = fs::last_write_time(x);
        std::string other = kXmp;
        other.replace(other.find("Rating=\"3\""), 10, "Rating=\"1\"");
        writeFile(x, other);
        fs::last_write_time(x, when);
        r = runIndex(cat, full);
        ratingOf(&after);
        CHECK(r.counts.updated == 3);
        CHECK_EQ(before, after);   // the sidecar was not opened again
    }

    // A source that is not reachable: the pass is interrupted and nothing is marked gone
    const int ghost = cat.addFolder(g(root / "nowhere" / "photos"), g(root / "nowhere"), "", true, "2026-01-01T00:00:00Z");
    CHECK(ghost > 0);
    r = runIndex(cat, opt);
    CHECK(r.state == "interrupted" && r.counts.unavailable == 1 && r.counts.missing == 0);
    CHECK_EQ(loadDataset(*db).dataset->rows(), 3u);

    // Only the folders asked for
    const int folderB = cat.addFolder(g(root / "B"), g(root), "", true, "2026-01-01T00:00:00Z");
    r = runIndex(cat, opt, {folderB});
    CHECK(r.state == "done" && r.counts.seen == 1 && r.counts.created == 1);
    CHECK_EQ(loadDataset(*db).dataset->rows(), 4u);

    // A file outside the allowed roots is ignored
    IndexOptions narrow = opt;
    narrow.roots = {g(root / "B")};
    r = runIndex(cat, narrow, {folderA});
    CHECK(r.counts.seen == 0);

    // The library off: no sidecar is read, the ratings stay unknown
    const fs::path other = root / "C";
    fs::create_directories(other);
    writeFile(other / "p.jpg", jpegWith("Cam P", "2020:01:01 00:00:00"));
    writeFile(other / "p.jpg.xmp", kXmp);
    const int folderC = cat.addFolder(g(other), g(root), "", true, "2026-01-01T00:00:00Z");
    IndexOptions off = opt;
    off.providers.clear();
    r = runIndex(cat, off, {folderC});
    CHECK(r.counts.created == 1);
    {
        const LoadResult l = loadDataset(*db);
        CHECK(!l.dataset->rating.known(0));    // the 2020 photo is the oldest: row 0
        CHECK(l.dataset->versions.state(0) == State::Absent);
    }

    // ExifTool missing: the pass does not start, and says why
    IndexOptions broken = opt;
    broken.exif.binary = "sillage-no-such-binary";
    r = runIndex(cat, broken);
    CHECK(!r.error.empty() && r.runId < 0);

    // A cancelled pass stops between two files, keeps what it read, and marks nothing gone: only a part was seen.
    {
        const fs::path stage = root / "cancel";
        fs::create_directories(stage);
        writeFile(stage / "a.jpg", jpegWith("Cam X", "2019:01:01 00:00:00"));
        writeFile(stage / "b.jpg", jpegWith("Cam Y", "2019:01:02 00:00:00"));
        writeFile(stage / "c.jpg", jpegWith("Cam Z", "2019:01:03 00:00:00"));
        const int folderD = cat.addFolder(g(stage), g(root), "", true, "2026-01-01T00:00:00Z");
        IndexOptions stopAfterOne = opt;
        int asked = 0;
        stopAfterOne.cancelled = [&] { return ++asked > 3; };   // asked once to count the folder, once before it, then before each file: one file is read
        r = runIndex(cat, stopAfterOne, {folderD});
        CHECK(r.error.empty() && r.state == "interrupted");
        CHECK_EQ(r.counts.created, 1);
        CHECK_EQ(r.counts.missing, 0);
        r = runIndex(cat, opt, {folderD});   // the next pass finishes the job, and counts the same three photos
        CHECK(r.state == "done" && r.counts.created == 2 && r.counts.seen == 3);
        // Cancelled before the first folder: nothing is read at all.
        IndexOptions never = opt;
        never.cancelled = [] { return true; };
        r = runIndex(cat, never, {folderD});
        CHECK(r.state == "interrupted" && r.counts.seen == 0 && r.counts.created == 0);
    }

    // Unreadable files stay in the catalog with their path, and are told apart: empty, a text under a photo's extension,
    // only zeros. A file repaired and read again is not one any more.
    {
        const fs::path damaged = root / "E";
        fs::create_directories(damaged);
        writeFile(damaged / "empty.jpg", "");
        writeFile(damaged / "text.jpg", "not an image at all");
        writeFile(damaged / "zeros.jpg", std::string(4096, '\0'));
        writeFile(damaged / "good.jpg", jpegWith("Cam E", "2018:01:01 00:00:00"));
        const int folderE = cat.addFolder(g(damaged), g(root), "", true, "2026-01-01T00:00:00Z");
        r = runIndex(cat, opt, {folderE});
        CHECK(r.state == "done" && r.counts.created == 4 && r.counts.errors == 3);
        const auto unreadablePaths = [&] {
            const LoadResult l = loadDataset(*db);
            Filter f;
            f.categories[Dim::Unreadable] = {"true"};
            std::string out;
            for (const std::uint32_t i : select(*l.dataset, f)) out += fs::u8path(l.paths[i]).filename().u8string() + " ";
            return out;
        };
        const std::string found = unreadablePaths();
        CHECK(found.find("empty.jpg") != std::string::npos && found.find("text.jpg") != std::string::npos);
        CHECK(found.find("zeros.jpg") != std::string::npos && found.find("good.jpg") == std::string::npos);
        writeFile(damaged / "empty.jpg", jpegWith("Cam E", "2018:01:02 00:00:00"));
        r = runIndex(cat, opt, {folderE});
        CHECK(unreadablePaths().find("empty.jpg") == std::string::npos);
    }

    // A catalog that refuses writes: the pass is not "done", and it says why (never a quiet success with data missing)
    {
        auto readOnly = Database::open(dbPath, Database::Mode::ReadOnly, &err);
        CHECK(readOnly != nullptr);
        Catalog locked(*readOnly);
        const IndexResult failed = runIndex(locked, opt);
        CHECK(failed.state == "failed" && !failed.error.empty() && failed.writeFailures > 0);
        CHECK(failed.counts.seen == 0);   // nothing is read when nothing can be recorded
    }

    db.reset();
    std::error_code ec;
    fs::remove_all(root, ec);
    return TEST_RESULT();
}

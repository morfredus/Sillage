// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Walking a folder: which files are images and which are sidecars, types, dates, the interruption, the
// allowed-root check, and the reachability check.
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>

#include "check.h"
#include "testfiles.h"
#include "sillage/scanner.h"

using namespace sillage::testing;

using namespace sillage;
namespace fs = std::filesystem;

namespace {
void touch(const fs::path& p, const std::string& content = "x") {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << content;
}
std::set<std::string> names(const ScanResult& r) {
    std::set<std::string> s;
    for (const FileEntry& f : r.files) s.insert(f.filename);
    return s;
}
std::set<std::string> sidecarNames(const ScanResult& r) {
    std::set<std::string> s;
    for (const SidecarFile& f : r.sidecars) s.insert(f.name);
    return s;
}
}  // namespace

int main() {
    // Types and extensions
    CHECK_EQ(fileTypeFor(".NEF"), std::string("raw"));
    CHECK_EQ(fileTypeFor("dng"), std::string("raw"));
    CHECK_EQ(fileTypeFor(".JPE"), std::string("jpeg"));
    CHECK_EQ(fileTypeFor(".tif"), std::string("tiff"));
    CHECK_EQ(fileTypeFor(".heif"), std::string("heic"));
    CHECK_EQ(fileTypeFor(".png"), std::string("png"));
    CHECK_EQ(fileTypeFor(".webp"), std::string("webp"));
    CHECK_EQ(fileTypeFor(".txt"), std::string("other"));
    CHECK(isImageExtension(".cr3") && isImageExtension("JPG") && !isImageExtension(".xmp") && !isImageExtension("."));

    const fs::path root = tempDir("sillage-scan-test-");
    // The tree: images in two cases, accents and spaces, sidecars of three kinds, noise, and a subfolder.
    touch(root / "DSC_0001.NEF", "raw!");
    touch(root / "DSC_0001.NEF.xmp");
    touch(root / "DSC_0001.xmp");
    touch(root / "DSC_0001.NEF.dop");
    touch(root / "photo.JPG");
    touch(root / ".xmp");                // a dotfile named like a sidecar: it is one
    touch(root / "notes.txt");
    touch(root / "no_extension");
    touch(root / "archive.tar.gz");
    touch(root / "sub" / "\xC3\xA9t\xC3\xA9 en famille.heic");
    touch(root / "sub" / "deeper" / "x.png");
    touch(root / "sub" / "deeper" / "x.png.xmp");
    touch(root / "sub" / "doc.pdf");

    // A full walk
    {
        const ScanResult r = scanFolder(root.generic_u8string());
        CHECK(r.completed && r.error.empty());
        CHECK_EQ(r.files.size(), 4u);
        CHECK(names(r) == (std::set<std::string>{"DSC_0001.NEF", "photo.JPG", "\xC3\xA9t\xC3\xA9 en famille.heic", "x.png"}));
        CHECK(sidecarNames(r) == (std::set<std::string>{"DSC_0001.NEF.xmp", "DSC_0001.xmp", "DSC_0001.NEF.dop", ".xmp", "x.png.xmp"}));
        for (const FileEntry& f : r.files) {
            if (f.filename == "DSC_0001.NEF") {
                CHECK_EQ(f.extension, std::string(".nef"));
                CHECK_EQ(f.fileType, std::string("raw"));
                CHECK_EQ(f.size, 4);
                CHECK(f.directory == root.generic_u8string());
                CHECK(f.path == root.generic_u8string() + "/DSC_0001.NEF");
                CHECK(!f.isSymlink);
                // The date is the file's own, in seconds since 1970: a file just written is dated about now.
                const std::int64_t now = std::chrono::duration_cast<std::chrono::seconds>(
                                             std::chrono::system_clock::now().time_since_epoch()).count();
                CHECK(f.mtime > now - 120 && f.mtime < now + 120);
            }
            if (f.filename == "photo.JPG") {
                CHECK_EQ(f.extension, std::string(".jpg"));
                CHECK_EQ(f.fileType, std::string("jpeg"));
            }
            if (f.filename == "x.png") CHECK(f.directory == root.generic_u8string() + "/sub/deeper");
        }
    }

    // Not recursive: the top folder only, sidecars included
    {
        ScanOptions o;
        o.recursive = false;
        const ScanResult r = scanFolder(root.generic_u8string(), o);
        CHECK(r.completed);
        CHECK(names(r) == (std::set<std::string>{"DSC_0001.NEF", "photo.JPG"}));
        CHECK_EQ(r.sidecars.size(), 4u);
    }

    // ART's profile is a sidecar by default.
    {
        touch(root / "art" / "IMG_1.DNG.arp");
        CHECK(sidecarNames(scanFolder((root / "art").generic_u8string(), ScanOptions{})) == (std::set<std::string>{"IMG_1.DNG.arp"}));
    }

    // Without sidecars, and with another set of sidecar extensions
    {
        ScanOptions o;
        o.collectSidecars = false;
        CHECK(scanFolder(root.generic_u8string(), o).sidecars.empty());
        ScanOptions p;
        p.sidecarExtensions = {".pp3"};
        touch(root / "DSC_0001.NEF.pp3");
        const ScanResult r = scanFolder(root.generic_u8string(), p);
        CHECK(sidecarNames(r) == (std::set<std::string>{"DSC_0001.NEF.pp3"}));
    }

    // Interrupted: the source goes away. The walk is incomplete and says why.
    {
        ScanOptions o;
        o.checkEvery = 2;
        int calls = 0;
        o.stillAvailable = [&] { return ++calls < 3; };
        const ScanResult r = scanFolder(root.generic_u8string(), o);
        CHECK(!r.completed && !r.error.empty());
        CHECK(calls == 3);
    }

    // A folder that does not exist, and a file given instead of a folder
    {
        const ScanResult missing = scanFolder((root / "nope").generic_u8string());
        CHECK(!missing.completed && !missing.error.empty());
        const ScanResult file = scanFolder((root / "notes.txt").generic_u8string());
        CHECK(!file.completed && !file.error.empty());
    }

    // A link to a file counts as a file, a link that leads nowhere does not (where links can be made)
    {
        std::error_code ec;
        fs::create_symlink(root / "photo.JPG", root / "link.JPG", ec);
        const bool linked = !ec;
        ec.clear();
        fs::create_symlink(root / "gone.jpg", root / "dead.JPG", ec);
        const ScanResult r = scanFolder(root.generic_u8string());
        CHECK(r.completed);
        if (linked) {
            CHECK(names(r).count("link.JPG") == 1);
            for (const FileEntry& f : r.files)
                if (f.filename == "link.JPG") CHECK(f.isSymlink);
        }
        CHECK(names(r).count("dead.JPG") == 0);
    }

    // Allowed roots
    {
        const std::string base = root.generic_u8string();
        CHECK(isWithinRoots(base + "/sub/deeper/x.png", {base}));
        CHECK(isWithinRoots(base, {base}));                                   // the root itself
        CHECK(isWithinRoots(base + "/sub/../photo.JPG", {base}));             // `..` is resolved
        CHECK(!isWithinRoots(base + "/../outside.jpg", {base}));              // and cannot escape
        CHECK(!isWithinRoots(base + "2/x.jpg", {base}));                      // a sibling with the same start
        CHECK(isWithinRoots(base + "/not/yet/there.jpg", {"/nowhere", base}));  // a file that is not there yet
        CHECK(!isWithinRoots(base, {}));

        // The catalog's own spelling of a path, whoever gives it.
        const std::string here = fs::current_path().generic_u8string() + "/";
        CHECK_EQ(normalizedPath("photos/2024/"), normalizedPath(here + "photos/2024"));
        CHECK_EQ(normalizedPath("photos//2024///x"), normalizedPath(here + "photos/2024/x"));
#ifndef _WIN32
        CHECK_EQ(normalizedPath("/"), std::string("/"));
        CHECK_EQ(normalizedPath("/photos//2024/"), std::string("/photos/2024"));
#endif
        CHECK_EQ(normalizedPath(""), std::string());
        // A relative path is the folder the program runs in, made whole, the same on every interface.
        CHECK_EQ(normalizedPath("rel/photos/"), normalizedPath(fs::current_path().generic_u8string() + "/rel/photos"));
        CHECK(fs::path(normalizedPath("rel")).is_absolute());
#ifndef _WIN32
        CHECK_EQ(normalizedPath("/photos/a\\b/"), std::string("/photos/a\\b"));   // a backslash is a letter of a name here
#endif
#ifdef _WIN32
        CHECK_EQ(normalizedPath("c:\\Photos\\2024"), std::string("C:/Photos/2024"));   // a drive letter has no case
        CHECK_EQ(normalizedPath("C:\\Photos\\2024\\"), std::string("C:/Photos/2024"));
        CHECK_EQ(normalizedPath("C:\\"), std::string("C:/"));
        CHECK_EQ(normalizedPath("\\\\nas\\share\\x"), std::string("//nas/share/x"));
        CHECK_EQ(normalizedPath("//nas//share/x/"), std::string("//nas/share/x"));
#endif
    }

    // Reachability
    CHECK(probeAccessible(root.generic_u8string(), 2000));
    CHECK(probeAccessible(root.generic_u8string(), 0));
    CHECK(!probeAccessible((root / "nope").generic_u8string(), 2000));
    CHECK(!probeAccessible((root / "notes.txt").generic_u8string(), 2000));   // a file is not a folder

    std::error_code ec;
    fs::remove_all(root, ec);
    return TEST_RESULT();
}

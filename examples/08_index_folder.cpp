// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Let Sillage read a folder of photos itself (ExifTool needed), into a catalog. The photos are only read.
// Run: 08_index_folder CATALOG.db PHOTO_FOLDER
#include "common.h"
#include "sillage/catalog.h"
#include "sillage/database.h"
#include "sillage/indexer.h"
#include "sillage/scanner.h"

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "usage: 08_index_folder CATALOG.db PHOTO_FOLDER\n";
        return 2;
    }
    std::string found;
    if (!sillage::ExifToolSession::probe("exiftool", &found)) {
        std::cerr << "ExifTool not found: " << found << "\n";
        return 77;  // "skipped" for the tests
    }
    std::string error;
    const auto db = sillage::Database::open(argv[1], sillage::Database::Mode::ReadWrite, &error);
    if (!db || !db->migrate(&error)) {
        std::cerr << error << "\n";
        return 1;
    }
    const std::string folder = sillage::normalizedPath(argv[2]);
    sillage::Catalog catalog(*db);
    if (catalog.addFolder(folder, folder, "", true, "") == 0) {
        std::cerr << catalog.error() << "\n";
        return 1;
    }
    sillage::IndexOptions options;
    options.roots = {folder};  // nothing outside these is read
    options.providers = {"darktable", "xmp", "rawtherapee", "art"};  // sidecars, best first
    options.trigger = "example";
    options.progress = [](const sillage::IndexProgress& p) {
        if (p.filesTotalFinal) std::cerr << "\r" << p.filesSeen << " / " << p.filesTotal;
    };
    // options.cancelled = [] { return userPressedStop(); };
    const sillage::IndexResult result = sillage::runIndex(catalog, options);
    std::cout << "\n" << result.state << ": " << result.counts.created << " new, " << result.counts.updated << " updated "
              << result.error << "\n";
    return result.state == "done" ? 0 : 1;
}

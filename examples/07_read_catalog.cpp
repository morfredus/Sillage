// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Read a catalog made by the Sillage application (or by example 08), read only, and analyse it.
// Run: 07_read_catalog path/to/sillage.db
#include <filesystem>

#include "common.h"
#include "sillage/database.h"
#include "sillage/engine.h"

int main(int argc, char** argv) {
    if (argc < 2 || !std::filesystem::exists(argv[1])) {
        std::cerr << "usage: 07_read_catalog CATALOG.db\n";
        return 77;  // "skipped" for the tests
    }
    std::string error;
    const auto db = sillage::Database::open(argv[1], sillage::Database::Mode::ReadOnly, &error);
    if (!db) {
        std::cerr << error << "\n";
        return 1;
    }
    const sillage::LoadResult loaded = sillage::loadDataset(*db);
    if (!loaded.dataset) {
        std::cerr << loaded.error << "\n";
        return 1;
    }
    sillage::Engine engine;
    engine.load(loaded.dataset);
    print("Photos by file type", engine.count({}, sillage::Dim::FileType));

    // The engine holds no path: loaded.paths gives, row for row, the file behind each photo.
    const sillage::Selection kept = sillage::select(*loaded.dataset, sillage::Filter{});
    for (std::size_t i = 0; i < kept.size() && i < 3; ++i) std::cout << loaded.paths[kept[i]] << "\n";
    return 0;
}

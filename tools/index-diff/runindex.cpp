// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Runs one indexing pass on a folder into a catalog file, for the differential check:
//   runindex <catalog.db> <root> <folder> <provider>...
#include <iostream>

#include "sillage/indexer.h"

using namespace sillage;

int main(int argc, char** argv) {
    if (argc < 4) return 2;
    std::string err;
    auto db = Database::open(argv[1], Database::Mode::ReadWrite, &err);
    if (!db || !db->migrate(&err)) { std::cerr << err << "\n"; return 2; }
    Catalog cat(*db);
    cat.addFolder(argv[3], argv[2], "", true, "2026-01-01T00:00:00Z");
    IndexOptions o;
    o.roots = {argv[2]};
    for (int i = 4; i < argc; ++i) o.providers.push_back(argv[i]);
    std::int64_t lastReported = 0;
    o.progress = [&](const IndexProgress& p) {
        if (p.filesSeen - lastReported >= 500) { lastReported = p.filesSeen; std::cerr << p.filesSeen << " / " << p.filesTotal << "\n"; }
    };
    const IndexResult r = runIndex(cat, o);
    std::cout << "state=" << r.state << " seen=" << r.counts.seen << " created=" << r.counts.created
              << " errors=" << r.counts.errors << " error=" << r.error << "\n";
    return r.state == "done" ? 0 : 1;
}

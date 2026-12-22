// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The shortest host: load photos described in JSON, ask one question.
// Run: 01_hello data/photos.json
#include "common.h"
#include "sillage/engine.h"

int main(int argc, char** argv) {
    sillage::Engine engine;
    const sillage::LoadReport report = engine.loadDatasetJson(readFile(argc > 1 ? argv[1] : "data/photos.json"));
    if (!report.ok) {
        std::cerr << report.error << "\n";
        return 1;
    }
    print("Photos by camera", engine.count(sillage::Filter{}, sillage::Dim::Camera));
    return 0;
}

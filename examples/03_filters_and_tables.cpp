// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Filters, histograms, a cross table and a summary.
#include "common.h"
#include "sillage/engine.h"

int main(int argc, char** argv) {
    using namespace sillage;
    Engine engine;
    if (!engine.loadDatasetJson(readFile(argc > 1 ? argv[1] : "data/photos.json")).ok) return 1;

    // Several choices inside a dimension are an OR, dimensions together are an AND.
    Filter filter;
    filter.categories[Dim::Camera] = {"Fujifilm X100VI"};
    filter.ranges[NumDim::Iso] = {{100, 400, ""}};  // both ends included
    filter.yearFrom = 2023;
    std::cout << "Photos kept: " << select(*engine.dataset(), filter).size() << "\n";

    print("Apertures, usual steps", engine.histogram(filter, NumDim::Aperture));
    print("ISO, my own steps", engine.histogram({}, NumDim::Iso, {{0, 400, "low"}, {401, 1600, "mid"}, {1601, 1e9, "high"}}));

    // Cameras against years, each cell holding the median aperture (and the number of photos).
    const Matrix table = engine.matrix({}, Axis::category(Dim::Camera), Axis::category(Dim::Year), Measure::MedianAperture);
    for (std::size_t r = 0; r < table.rowLabels.size(); ++r)
        for (std::size_t c = 0; c < table.colLabels.size(); ++c) {
            const Cell& cell = table.cells[r * table.colLabels.size() + c];
            if (cell.stat.value)
                std::cout << table.rowLabels[r] << " in " << table.colLabels[c] << ": f/" << *cell.stat.value << " over "
                          << cell.photos << " photos\n";
        }

    // A value nobody has is empty, never 0.
    const Summary summary = engine.summary(filter);
    if (summary.iso.value) std::cout << "Median ISO: " << *summary.iso.value << " (known on " << summary.iso.known << ")\n";
    return 0;
}

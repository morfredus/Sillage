// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The JSON door: one request in, one answer out. Handy to relay requests from a web page or another process.
// It never throws: a mistake comes back as {"ok":false,"error":{...}}.
#include "common.h"
#include "sillage/engine.h"

int main(int argc, char** argv) {
    sillage::Engine engine;
    if (!engine.loadDatasetJson(readFile(argc > 1 ? argv[1] : "data/photos.json")).ok) return 1;

    std::cout << engine.call(R"({"v":1,"id":"a","op":"histogram","dim":"lens"})") << "\n";
    std::cout << engine.call(R"({"v":1,"id":"b","op":"summary","query":{"filters":{"year":[2024]}}})") << "\n";
    // A misspelled filter is an error, never an empty filter.
    std::cout << engine.call(R"({"v":1,"id":"c","op":"count","query":{"filters":{"camra":["x"]}}})") << "\n";

    // A filter can be kept as text ("my cameras") and read back later.
    sillage::Filter mine;
    mine.categories[sillage::Dim::Camera] = {"Nikon D7200"};
    const std::string saved = sillage::filterToJson(mine);
    sillage::Filter again;
    std::string error;
    if (!sillage::filterFromJson(saved, again, &error)) return 1;
    std::cout << saved << "\n";
    return 0;
}

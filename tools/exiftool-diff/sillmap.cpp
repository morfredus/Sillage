// sillage side: the same job with the engine's exiftool provider.
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include "sillage/exiftool.h"
using namespace sillage; using json = nlohmann::json;
template <class T> static json opt(const std::optional<T>& v) { return v ? json(*v) : json(nullptr); }
int main(int, char** argv) {
    std::ifstream in(argv[1], std::ios::binary); std::string line;
    if (argv[2] && std::string(argv[2]) == "args") { for (auto& a : exifArguments("X", true, false)) std::cout << a << "\n"; return 0; }
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        const ExifRecord r = parseExifOutput(line);
        json o; { const json d = json::parse(line, nullptr, false); o["src"] = d.is_array() && !d.empty() && d.front().contains("SourceFile") ? d.front()["SourceFile"] : json(nullptr); }
        o["ok"] = r.ok;
        if (!r.ok) { o["error"] = r.error; std::cout << o.dump() << "\n"; continue; }
        o["takenAt"] = opt(r.takenAt); o["make"] = opt(r.make); o["model"] = opt(r.model); o["lens"] = opt(r.lens);
        o["focal"] = opt(r.focalLength); o["focal35"] = opt(r.focalLength35); o["aperture"] = opt(r.aperture);
        o["shutterText"] = opt(r.shutterText); o["shutterS"] = opt(r.shutterSeconds); o["iso"] = opt(r.iso);
        o["expComp"] = opt(r.exposureCompensation); o["rating"] = opt(r.rating); o["lat"] = opt(r.latitude); o["lon"] = opt(r.longitude);
        const ProviderRead e = readEmbedded(r.rawJson);
        json em; em["source"] = e.source; em["rating"] = opt(e.rating); em["rejected"] = opt(e.rejected);
        em["hasLabels"] = e.hasLabels; em["labels"] = e.labels; em["hasKeywords"] = e.hasKeywords; em["keywords"] = e.keywords;
        em["title"] = opt(e.title); em["description"] = opt(e.description); em["creator"] = opt(e.creator); em["rights"] = opt(e.rights);
        o["embedded"] = em; std::cout << o.dump() << "\n";
    }
}

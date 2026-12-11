// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Differential check of an indexing pass: the dataset read from a catalog sillage has just built, against the
// rows of morfPhoto's own JSON export that are the same photos (same fingerprint: name, size, shooting date).
//   compare-subset <catalog.db> <morfphoto-dataset.json>
// The folder id is left out: it belongs to the catalog of each program, not to the photo.
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "sillage/database.h"
#include "sillage/json_dataset.h"

using namespace sillage;

namespace {
std::map<std::string, int> differences;
int shown = 0;
void diff(const char* col, std::size_t row, const std::string& a, const std::string& b) {
    ++differences[col];
    if (shown++ < 25) std::cout << "DIFF " << col << " row " << row << ": sillage=" << a << " morfphoto=" << b << "\n";
}
const char* st(State s) { return s == State::Known ? "known" : s == State::Absent ? "absent" : "unusable"; }
template <class C>
void num(const char* name, const C& a, std::size_t i, const C& b, std::size_t j) {
    if (a.state(i) != b.state(j)) return diff(name, i, st(a.state(i)), st(b.state(j)));
    if (a.known(i) && a.value(i) != b.value(j)) diff(name, i, std::to_string(a.value(i)), std::to_string(b.value(j)));
}
void dict(const char* name, const DictColumn& a, std::size_t i, const DictColumn& b, std::size_t j) {
    if (a.state(i) != b.state(j)) return diff(name, i, st(a.state(i)), st(b.state(j)));
    if (a.known(i) && a.text(i) != b.text(j)) diff(name, i, a.text(i), b.text(j));
}
void sets(const char* name, const SetColumn& a, std::size_t i, const SetColumn& b, std::size_t j) {
    if (a.state(i) != b.state(j)) return diff(name, i, st(a.state(i)), st(b.state(j)));
    if (!a.known(i)) return;
    std::string x, y;
    for (int c : a.codes(i)) x += a.dictionary()[static_cast<std::size_t>(c)] + "|";
    for (int c : b.codes(j)) y += b.dictionary()[static_cast<std::size_t>(c)] + "|";
    if (x != y) diff(name, i, x, y);
}
}  // namespace

int main(int, char** argv) {
    std::string err;
    auto db = Database::open(argv[1], Database::Mode::ReadOnly, &err);
    if (!db) { std::cout << err << "\n"; return 2; }
    const LoadResult mine = loadDataset(*db);
    std::ifstream f(argv[2], std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    const ImportResult theirs = importDatasetJson(ss.str());
    if (!mine.dataset || !theirs.dataset) { std::cout << mine.error << theirs.error << "\n"; return 2; }
    const Dataset& a = *mine.dataset;
    const Dataset& b = *theirs.dataset;
    // The other side, by fingerprint: several rows can share one (a copy of a file), taken in order.
    std::multimap<std::uint64_t, std::size_t> byPrint;
    for (std::size_t j = 0; j < b.rows(); ++j) byPrint.emplace(b.fingerprint.value(j), j);
    std::size_t matched = 0, missing = 0;
    for (std::size_t i = 0; i < a.rows(); ++i) {
        auto it = byPrint.find(a.fingerprint.value(i));
        if (it == byPrint.end()) { ++missing; if (shown++ < 25) std::cout << "NO MATCH row " << i << "\n"; continue; }
        const std::size_t j = it->second;
        byPrint.erase(it);
        ++matched;
        num("taken_at", a.takenAt, i, b.takenAt, j);
        dict("camera", a.camera, i, b.camera, j); dict("lens", a.lens, i, b.lens, j); dict("file_type", a.fileType, i, b.fileType, j);
        dict("context", a.context, i, b.context, j); dict("subject", a.subject, i, b.subject, j);
        dict("source", a.source, i, b.source, j); dict("gps_source", a.gpsSource, i, b.gpsSource, j);
        num("focal_length", a.focalLength, i, b.focalLength, j); num("focal_length_35mm", a.focalLength35, i, b.focalLength35, j);
        num("aperture", a.aperture, i, b.aperture, j); num("iso", a.iso, i, b.iso, j);
        num("shutter_speed_s", a.shutterSpeedS, i, b.shutterSpeedS, j);
        num("latitude", a.latitude, i, b.latitude, j); num("longitude", a.longitude, i, b.longitude, j);
        num("rating", a.rating, i, b.rating, j); num("rating_max", a.ratingMax, i, b.ratingMax, j); num("versions", a.versions, i, b.versions, j);
        num("rejected", a.rejected, i, b.rejected, j); num("edited", a.edited, i, b.edited, j);
        num("edited_any", a.editedAny, i, b.editedAny, j); num("picked", a.picked, i, b.picked, j);
        sets("keywords", a.keywords, i, b.keywords, j); sets("color_labels", a.colorLabels, i, b.colorLabels, j);
    }
    std::cout << "sillage rows=" << a.rows() << " matched=" << matched << " without match=" << missing << "\n";
    int total = 0;
    for (const auto& kv : differences) { std::cout << "  " << kv.first << ": " << kv.second << "\n"; total += kv.second; }
    std::cout << (total == 0 && missing == 0 ? "IDENTICAL" : "DIFFERENT") << "\n";
    return total == 0 && missing == 0 ? 0 : 1;
}

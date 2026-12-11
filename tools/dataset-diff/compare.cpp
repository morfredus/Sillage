// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Differential check: the dataset read straight from a morfPhoto database, against the dataset morfPhoto
// itself exported as JSON from the same base. Every cell of every column, with its state, must agree.
//   compare <photos.db> <dataset.json>
// Both files come from the same moment of the same base; neither is stored in the repository.
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "sillage/database.h"
#include "sillage/json_dataset.h"

using namespace sillage;

namespace {
int differences = 0;
template <class A, class B>
void report(const char* column, std::size_t row, const A& a, const B& b) {
    if (++differences <= 15) std::cout << "DIFF " << column << " row " << row << ": db=" << a << " json=" << b << "\n";
}
const char* st(State s) { return s == State::Known ? "known" : s == State::Absent ? "absent" : "unusable"; }

template <class C>
void numeric(const char* name, const C& a, const C& b) {
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a.state(i) != b.state(i)) { report(name, i, st(a.state(i)), st(b.state(i))); continue; }
        if (a.known(i) && a.value(i) != b.value(i)) report(name, i, a.value(i), b.value(i));
    }
}
void dict(const char* name, const DictColumn& a, const DictColumn& b) {
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a.state(i) != b.state(i)) { report(name, i, st(a.state(i)), st(b.state(i))); continue; }
        if (a.known(i) && a.text(i) != b.text(i)) report(name, i, a.text(i), b.text(i));
    }
}
void sets(const char* name, const SetColumn& a, const SetColumn& b) {
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a.state(i) != b.state(i)) { report(name, i, st(a.state(i)), st(b.state(i))); continue; }
        if (!a.known(i)) continue;
        std::string x, y;
        for (int c : a.codes(i)) x += a.dictionary()[static_cast<std::size_t>(c)] + "|";
        for (int c : b.codes(i)) y += b.dictionary()[static_cast<std::size_t>(c)] + "|";
        if (x != y) report(name, i, x, y);
    }
}
}  // namespace

int main(int, char** argv) {
    std::string err;
    auto db = Database::open(argv[1], Database::Mode::ReadOnly, &err);
    if (!db) { std::cout << err << "\n"; return 2; }
    const LoadResult fromDb = loadDataset(*db);
    if (!fromDb.dataset) { std::cout << fromDb.error << "\n"; return 2; }
    std::ifstream f(argv[2], std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    const ImportResult fromJson = importDatasetJson(ss.str());
    if (!fromJson.dataset) { std::cout << fromJson.error << "\n"; return 2; }
    const Dataset& a = *fromDb.dataset;
    const Dataset& b = *fromJson.dataset;
    std::cout << "rows: db=" << a.rows() << " json=" << b.rows() << "\n";
    if (a.rows() != b.rows()) return 1;
    numeric("taken_at", a.takenAt, b.takenAt);
    numeric("year", a.year, b.year);
    numeric("month", a.month, b.month);
    dict("camera", a.camera, b.camera); dict("lens", a.lens, b.lens); dict("file_type", a.fileType, b.fileType);
    dict("context", a.context, b.context); dict("subject", a.subject, b.subject);
    dict("source", a.source, b.source); dict("gps_source", a.gpsSource, b.gpsSource);
    numeric("focal_length", a.focalLength, b.focalLength); numeric("focal_length_35mm", a.focalLength35, b.focalLength35);
    numeric("aperture", a.aperture, b.aperture); numeric("iso", a.iso, b.iso);
    numeric("shutter_speed_s", a.shutterSpeedS, b.shutterSpeedS);
    numeric("latitude", a.latitude, b.latitude); numeric("longitude", a.longitude, b.longitude);
    numeric("folder_id", a.folderId, b.folderId); numeric("rating", a.rating, b.rating);
    numeric("rating_max", a.ratingMax, b.ratingMax); numeric("versions", a.versions, b.versions);
    numeric("rejected", a.rejected, b.rejected); numeric("edited", a.edited, b.edited);
    numeric("edited_any", a.editedAny, b.editedAny); numeric("picked", a.picked, b.picked);
    numeric("fingerprint", a.fingerprint, b.fingerprint);
    sets("keywords", a.keywords, b.keywords); sets("color_labels", a.colorLabels, b.colorLabels);
    if (a.folderLabels != b.folderLabels) report("folders", 0, a.folderLabels.size(), b.folderLabels.size());
    for (const std::string& w : fromDb.warnings) std::cout << "db warning: " << w << "\n";
    for (const std::string& w : fromJson.warnings) std::cout << "json warning: " << w << "\n";
    std::cout << (differences == 0 ? "IDENTICAL" : "DIFFERENT") << " (" << differences << " differences)\n";
    return differences == 0 ? 0 : 1;
}

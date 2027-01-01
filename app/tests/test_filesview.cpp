// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The list of files: it follows the filter, and gives name, folder and date of each file kept.
#include <QApplication>
#include <QDir>

#include "FilesView.h"
#include "check.h"

using namespace sillage;
using namespace sillage::app;

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    DatasetBuilder builder;
    Photo photo;
    photo.camera = Value<std::string>::known("D700");
    photo.takenAt = Value<std::int64_t>::known(86400 + 3600 + 60);  // 1970-01-02 01:01
    builder.add(photo);
    photo.camera = Value<std::string>::known("X-T5");
    photo.takenAt = Value<std::int64_t>::absent();
    photo.latitude = Value<double>::known(48.85802);
    photo.longitude = Value<double>::known(-2.295215);
    builder.add(photo);
    Engine engine;
    engine.load(builder.build());
    const std::vector<std::string> paths = {"/photos/a/one.nef", "/photos/b/two.raf"};

    FilesView view;
    view.show(&engine, Filter{}, &paths);
    CHECK_EQ(view.exportTable().size(), 3);  // the header and one line per file
    Filter only;
    only.categories[Dim::Camera] = {"D700"};
    view.show(&engine, only, &paths);
    const CsvTable table = view.exportTable();
    CHECK_EQ(table.size(), 2);
    CHECK(table.size() == 2 && table[1][0].toString() == QStringLiteral("one.nef"));
    CHECK(table.size() == 2 && table[1][1].toString() == QDir::toNativeSeparators(QStringLiteral("/photos/a")));
    CHECK(table.size() == 2 && table[1][2].toString() == QStringLiteral("1970-01-02 01:01"));
    // A position in decimal degrees with a point; nothing where the photo has none.
    CHECK(table.size() == 2 && table[0][5].toString() == QStringLiteral("Latitude") && table[1][5].toString().isEmpty());
    view.show(&engine, Filter{}, &paths);
    const CsvTable all = view.exportTable();
    CHECK(all.size() == 3 && all[2][5].toString() == QStringLiteral("48.858020") && all[2][6].toString() == QStringLiteral("-2.295215"));
    view.show(nullptr, Filter{}, nullptr);
    CHECK_EQ(view.exportTable().size(), 1);
    return TEST_RESULT();
}

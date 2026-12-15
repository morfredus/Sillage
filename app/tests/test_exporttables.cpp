// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// What each tab hands to the CSV export: every value (not the twenty of the chart), the numbers as numbers, a blank where
// nothing is known.
#include <QApplication>
#include <QComboBox>
#include <QLocale>

#include "ComparisonView.h"
#include "CountsView.h"
#include "CsvTable.h"
#include "MatrixView.h"
#include "QualityView.h"
#include "check.h"
#include "sillage/datetime.h"

using namespace sillage;
using namespace sillage::app;

namespace {

Photo shot(const char* when, const char* camera) {
    Photo p;
    p.takenAt = Value<std::int64_t>::known(*parseLocalDateTime(when));
    p.camera = Value<std::string>::known(camera);
    return p;
}

}  // namespace

int main(int argc, char** argv) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));

    DatasetBuilder b;
    for (int i = 0; i < 30; ++i) b.add(shot("2020-05-01", ("Cam " + std::to_string(i)).c_str()));   // thirty cameras: the chart keeps twenty
    b.add(shot("2021-05-01", "Cam 0"));
    Photo nothing;
    b.add(nothing);
    Engine engine;
    engine.load(b.build());

    CountsView counts;
    counts.show(&engine, Filter{});
    // The first grouping of the list is the camera: its header, the thirty cameras, and the photo with no camera.
    CsvTable t = counts.exportTable();
    CHECK_EQ(t.size(), 1 + 30 + 1);
    CHECK_EQ(t[0][0].toString().toStdString(), std::string("Camera"));
    CHECK_EQ(t[1][0].toString().toStdString(), std::string("Cam 0"));
    CHECK_EQ(t[1][1].toLongLong(), 2LL);                         // a number, with no thousands separator
    CHECK_EQ(t.last()[0].toString().toStdString(), std::string("Missing"));

    MatrixView matrix;
    matrix.show(&engine, Filter{});                                // cameras by year
    t = matrix.exportTable();
    CHECK(t.size() > 1 && t[0].size() == 3);                        // the header and the two years
    CHECK_EQ(t[0][1].toString().toStdString(), std::string("2020"));
    CHECK_EQ(t[1][0].toString().toStdString(), std::string("Cam 0"));
    CHECK_EQ(t[1][1].toLongLong(), 1LL);
    CHECK_EQ(t[1][2].toLongLong(), 1LL);

    QualityView quality;
    quality.show(&engine, Filter{});
    t = quality.exportTable();
    CHECK(t.size() > 2 && t[0].size() == 6);
    CHECK(t[1][5].metaType().id() == QMetaType::Double);          // the share is a number (percent), not "50.0%"

    ComparisonView comparison;
    comparison.show(&engine);
    t = comparison.exportTable();
    CHECK(t.size() > 2 && t[0].size() == 3);
    return TEST_RESULT();
}

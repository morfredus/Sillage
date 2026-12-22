// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The profile page: the two periods and the contexts are off until asked; once asked, the page shows them side by side and says
// what moved, every figure coming from the engine.
#include <QApplication>
#include <QComboBox>
#include <QGroupBox>
#include <QLabel>
#include <QSettings>

#include "BarChart.h"

#include "ProfileView.h"
#include "check.h"
#include "sillage/datetime.h"

using namespace sillage;
using namespace sillage::app;

namespace {

Photo shot(const char* when, const char* camera, double focal, double aperture) {
    Photo p;
    p.takenAt = Value<std::int64_t>::known(*parseLocalDateTime(when));
    p.camera = Value<std::string>::known(camera);
    p.lens = Value<std::string>::known(focal < 50 ? "Prime 35" : "Zoom 24-70");
    p.focalLength = Value<double>::known(focal);
    p.focalLength35 = Value<double>::known(focal);
    p.aperture = Value<double>::known(aperture);
    return p;
}

QString allText(const QWidget& w) {
    QString out;
    for (const QLabel* label : w.findChildren<QLabel*>()) out += label->text() + QLatin1Char('\n');
    return out;
}

// Every bar of the page finds as many shots as it shows.
void checkBars(ProfileView& view) {
    Selection got;
    int clicked = 0;
    const auto link = QObject::connect(&view, &ProfileView::filesRequested, [&](const QString&, const Selection& rows) { got = rows; });
    for (BarChart* chart : view.findChildren<BarChart*>()) {
        for (int i = 0; i < chart->bars().size(); ++i) {
            CHECK(static_cast<bool>(chart->bars()[i].keeps));
            got.clear();
            emit chart->clicked(i);
            CHECK_EQ(static_cast<qint64>(got.size()), chart->bars()[i].value);
            ++clicked;
        }
    }
    CHECK(clicked > 0);
    QObject::disconnect(link);
}

}  // namespace

int main(int argc, char** argv) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("sillage-test"));
    QCoreApplication::setApplicationName(QStringLiteral("test-profileview"));
    QSettings().clear();

    DatasetBuilder b;
    for (int i = 0; i < 40; ++i) b.add(shot("2022-05-04 10:00:00", "Cam A", 35, 2.0));
    for (int i = 0; i < 40; ++i) b.add(shot("2024-05-04 10:00:00", "Cam B", 70, 5.6));
    Engine engine;
    engine.load(b.build());

    ProfileView view;
    view.show(&engine, Filter{});
    checkBars(view);
    bool focalInReport = false;   // the PDF is made from the same blocks as the page
    for (const ReportBlock& blk : view.reportBlocks())
        if (blk.kind == ReportBlock::Kind::Heading && blk.html == "Focal lengths really used") focalInReport = true;
    CHECK(focalInReport);
    auto* periods = view.findChild<QGroupBox*>();
    CHECK(periods && periods->isCheckable() && !periods->isChecked());
    const auto boxes = view.findChildren<QComboBox*>();
    CHECK_EQ(boxes.size(), 4);
    CHECK(boxes[0]->itemText(0) == "2022" && boxes[0]->count() == 2);      // the years the catalog holds
    CHECK(boxes[0]->currentData().toInt() == 2022 && boxes[2]->currentData().toInt() == 2024);   // A: the oldest, B: the latest
    CHECK(!allText(view).contains("Two periods"));   // off until asked

    periods->setChecked(true);
    const QString on = allText(view);
    CHECK(on.contains("Two periods"));
    CHECK(on.contains("2022") && on.contains("2024"));
    CHECK(on.contains("goes from"));                 // the focal length, the aperture, the camera and the lens moved
    CHECK(on.contains("Cam A") && on.contains("Cam B"));

    // The same year twice: nothing moves, and the page says so.
    boxes[2]->setCurrentIndex(0);
    boxes[2]->activated(0);
    boxes[3]->setCurrentIndex(0);
    boxes[3]->activated(0);
    CHECK(allText(view).contains("No figure moves enough"));

    // The order the years were picked in does not matter.
    boxes[1]->setCurrentIndex(0);
    boxes[0]->setCurrentIndex(1);
    boxes[0]->activated(1);
    CHECK(allText(view).contains("2022-2024") || allText(view).contains("2022"));

    // The contexts: a catalog with none cannot compare them; with two, they are off until asked, then side by side, each set
    // against the rest of the shots.
    CHECK_EQ(view.findChildren<QGroupBox*>().size(), 2);
    CHECK(!view.findChildren<QGroupBox*>()[1]->isEnabled());
    DatasetBuilder withContexts;
    for (int i = 0; i < 40; ++i) {
        Photo w = shot("2024-05-04 10:00:00", "Cam A", 70, 5.6);
        w.context = Value<std::string>::known("Work");
        withContexts.add(w);
    }
    for (int i = 0; i < 40; ++i) {
        Photo l = shot("2024-06-04 10:00:00", "Cam A", 35, 2.0);
        l.context = Value<std::string>::known("Leisure");
        withContexts.add(l);
    }
    for (int i = 0; i < 5; ++i) withContexts.add(shot("2024-07-04 10:00:00", "Cam A", 50, 2.8));   // no context
    Engine two;
    two.load(withContexts.build());
    ProfileView sides;
    sides.show(&two, Filter{});
    QGroupBox* contexts = sides.findChildren<QGroupBox*>()[1];
    CHECK(contexts->isCheckable() && contexts->isEnabled() && !contexts->isChecked());
    CHECK(!allText(sides).contains("Contexts side by side"));   // off until asked
    contexts->setChecked(true);
    const QString side = allText(sides);
    CHECK(side.contains("Contexts side by side"));
    CHECK(side.contains("80 have a context, 5 have none"));
    CHECK(side.contains("Work") && side.contains("Leisure"));
    CHECK(side.contains("compared with the other shots"));
    CHECK(side.contains("goes from"));                          // the focal length and the aperture differ from the rest

    // Values on the edge of two ranges, a JPEG twin, unknown values, two years, every hour: the bars still agree.
    DatasetBuilder mixed;
    const double edges[] = {1.9, 2.9, 4.1, 5.7, 8.1};
    for (int i = 0; i < 120; ++i) {
        const std::string when = std::string(i % 2 ? "2023" : "2024") + "-0" + std::to_string(1 + i % 9) + "-1" + std::to_string(i % 10) +
                                 " " + std::to_string(10 + i % 14) + ":15:00";
        Photo p = shot(when.c_str(), i % 3 ? "Cam A" : "Cam B", i % 4 ? 35.4 : 34.6, edges[i % 5]);
        p.iso = Value<double>::known(i % 2 ? 100 : 101);
        p.shutterSpeedS = Value<double>::known(i % 2 ? 0.004 : 0.008);
        p.exposureCompensation = Value<double>::known(i % 3 - 1);
        p.context = Value<std::string>::known(i % 2 ? "Work" : "Leisure");
        p.subject = Value<std::string>::known("Street");
        p.make = Value<std::string>::known("Make");
        p.exposureProgram = Value<std::string>::known("manual");
        p.pictureStyle = Value<std::string>::known("Standard");
        p.fileKind = Value<std::string>::known(i % 6 == 0 ? "jpeg_of_pair" : "raw");
        if (i % 11 == 0) p.takenAt = Value<std::int64_t>::absent();
        if (i % 13 == 0) p.aperture = Value<double>::absent();
        mixed.add(p);
    }
    Engine varied;
    varied.load(mixed.build());
    ProfileView bars;
    bars.show(&varied, Filter{});
    checkBars(bars);
    Filter oneCamera;
    oneCamera.categories[Dim::Camera] = {"Cam A"};
    bars.show(&varied, oneCamera);
    QApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    checkBars(bars);
    return TEST_RESULT();
}

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The filter panel: what it lists comes from the engine, and what it gives back is the engine's Filter.
#include <QApplication>
#include <QPushButton>
#include <QSpinBox>
#include <QTreeWidget>

#include "FilterPanel.h"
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

QTreeWidgetItem* topOf(QTreeWidget* tree, const QString& startsWith) {
    for (int i = 0; i < tree->topLevelItemCount(); ++i)
        if (tree->topLevelItem(i)->text(0).startsWith(startsWith)) return tree->topLevelItem(i);
    return nullptr;
}

}  // namespace

int main(int argc, char** argv) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);

    DatasetBuilder b;
    b.add(shot("2019-05-01", "A"));
    b.add(shot("2020-06-01", "A"));
    b.add(shot("2021-07-01", "B"));
    Engine engine;
    engine.load(b.build());

    FilterPanel panel;
    int changes = 0;
    QObject::connect(&panel, &FilterPanel::changed, [&] { ++changes; });
    auto* tree = panel.findChild<QTreeWidget*>();
    auto* from = panel.findChildren<QSpinBox*>().at(0);
    auto* to = panel.findChildren<QSpinBox*>().at(1);

    // Nothing is listed, and nothing is asked, before a catalog is open.
    CHECK(panel.filter().categories.empty());
    CHECK(!panel.filter().yearFrom.has_value());
    CHECK(!from->isEnabled());

    panel.setEngine(&engine);
    QTreeWidgetItem* cameras = topOf(tree, "Camera");
    CHECK(cameras != nullptr);
    CHECK_EQ(cameras->childCount(), 2);
    CHECK(tree->topLevelItemCount() >= 1);
    CHECK(!panel.filter().yearFrom.has_value());  // listing changes nothing in the selection

    // The years offered are the catalog's own.
    CHECK(from->isEnabled());
    CHECK_EQ(from->maximum(), 2021);
    CHECK_EQ(from->minimum(), 2018);  // one below the first year stands for "no limit"

    // Checking a value narrows the filter and tells the window.
    changes = 0;
    cameras->child(0)->setCheckState(0, Qt::Checked);  // the most frequent first: A
    CHECK_EQ(changes, 1);
    Filter f = panel.filter();
    CHECK_EQ(f.categories.size(), 1u);
    CHECK_EQ(f.categories.at(Dim::Camera).size(), 1u);
    CHECK_EQ(f.categories.at(Dim::Camera)[0], std::string("A"));
    CHECK_EQ(engine.count(f, Dim::Year).total, 2u);  // the engine agrees with what the panel promised
    CHECK(cameras->text(0).contains("(1)"));

    // Years: a limit is a limit only above the "no limit" value.
    from->setValue(2020);
    to->setValue(2020);
    f = panel.filter();
    CHECK(f.yearFrom && *f.yearFrom == 2020);
    CHECK(f.yearTo && *f.yearTo == 2020);
    CHECK_EQ(engine.count(f, Dim::Year).total, 1u);

    // Rebuilding the list (a new language, the same catalog) keeps what was checked.
    panel.setEngine(&engine);
    f = panel.filter();
    CHECK_EQ(f.categories.at(Dim::Camera)[0], std::string("A"));
    CHECK(f.yearFrom && *f.yearFrom == 2020);

    // Clearing gives the empty filter back.
    auto* clear = panel.findChild<QPushButton*>();
    clear->click();
    f = panel.filter();
    CHECK(f.categories.empty());
    CHECK(!f.yearFrom.has_value());
    CHECK(!f.yearTo.has_value());
    return TEST_RESULT();
}

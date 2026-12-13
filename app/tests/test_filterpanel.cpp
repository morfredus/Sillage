// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The filter panel: what it lists comes from the engine, and what it gives back is the engine's Filter.
#include <QApplication>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTreeWidget>

#include "FilterPanel.h"
#include "check.h"
#include "sillage/datetime.h"

using namespace sillage;
using namespace sillage::app;

namespace {

Photo shot(const char* when, const char* camera, bool picked = false, bool rejected = false) {
    Photo p;
    p.takenAt = Value<std::int64_t>::known(*parseLocalDateTime(when));
    p.camera = Value<std::string>::known(camera);
    p.picked = Value<bool>::known(picked);
    p.rejected = Value<bool>::known(rejected);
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
    b.add(shot("2019-05-01", "FUJIFILM X-T5", true));
    b.add(shot("2020-06-01", "FUJIFILM X-T5", false, true));
    b.add(shot("2021-07-01", "Canon EOS R"));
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
    CHECK_EQ(cameras->childCount(), 3);  // the search box first, then the two cameras
    CHECK(tree->topLevelItemCount() >= 1);
    CHECK(!panel.filter().yearFrom.has_value());  // listing changes nothing in the selection

    // The years offered are the catalog's own.
    CHECK(from->isEnabled());
    CHECK_EQ(from->maximum(), 2021);
    CHECK_EQ(from->minimum(), 2018);  // one below the first year stands for "no limit"

    // Checking a value narrows the filter and tells the window.
    changes = 0;
    cameras->child(1)->setCheckState(0, Qt::Checked);  // the most frequent first: the X-T5
    CHECK_EQ(changes, 1);
    Filter f = panel.filter();
    CHECK_EQ(f.categories.size(), 1u);
    CHECK_EQ(f.categories.at(Dim::Camera).size(), 1u);
    CHECK_EQ(f.categories.at(Dim::Camera)[0], std::string("FUJIFILM X-T5"));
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
    CHECK_EQ(f.categories.at(Dim::Camera)[0], std::string("FUJIFILM X-T5"));
    CHECK(f.yearFrom && *f.yearFrom == 2020);

    // The search box narrows the list of cameras; a camera it hides stays checked, and counted in the title.
    cameras = topOf(tree, "Camera");
    auto* search = qobject_cast<QLineEdit*>(tree->itemWidget(cameras->child(0), 0));
    CHECK(search != nullptr);
    changes = 0;
    search->setText("canon");
    CHECK(cameras->child(1)->isHidden() && !cameras->child(2)->isHidden());   // the X-T5 is hidden, the Canon shown
    CHECK_EQ(changes, 0);                                                     // looking for a value does not change the filter
    CHECK(cameras->text(0).contains("(1)"));
    CHECK_EQ(panel.filter().categories.at(Dim::Camera).size(), 1u);
    panel.setEngine(&engine);                                                 // rebuilt: the search is kept
    cameras = topOf(tree, "Camera");
    CHECK(cameras->child(1)->isHidden() && !cameras->child(2)->isHidden());
    search = qobject_cast<QLineEdit*>(tree->itemWidget(cameras->child(0), 0));
    search->setText("");
    CHECK(!cameras->child(1)->isHidden() && !cameras->child(2)->isHidden());
    // The groups with a few values have no search box.
    for (const char* name : {"Files of the shot", "Metadata source", "Rating", "Lens kind"}) {
        QTreeWidgetItem* group = topOf(tree, name);
        if (group) CHECK(group->childCount() == 0 || group->child(0)->data(0, Qt::UserRole + 1).isValid());
    }

    // Picked and rejected stand under one title, a box each, and the filter gives them back as the engine's two dimensions.
    QTreeWidgetItem* flag = topOf(tree, "Flag");
    CHECK(flag != nullptr);
    CHECK_EQ(flag->childCount(), 2);
    CHECK(topOf(tree, "Rejected") == nullptr && topOf(tree, "Picked") == nullptr);
    flag->child(1)->setCheckState(0, Qt::Checked);
    f = panel.filter();
    CHECK(f.categories.count(Dim::Rejected) == 1 || f.categories.count(Dim::Picked) == 1);
    CHECK_EQ(engine.count(f, Dim::Year).total, 1u);   // with the X-T5 and the year limit: the photo of 2020 only, which is rejected
    CHECK(flag->text(0).contains("(1)"));

    // Clearing gives the empty filter back.
    auto* clear = panel.findChild<QPushButton*>();
    clear->click();
    f = panel.filter();
    CHECK(f.categories.empty());
    CHECK(!f.yearFrom.has_value());
    CHECK(!f.yearTo.has_value());
    return TEST_RESULT();
}

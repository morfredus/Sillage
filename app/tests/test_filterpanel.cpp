// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The filter panel: what it lists comes from the engine, and what it gives back is the engine's Filter.
#include <QApplication>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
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
    QCoreApplication::setOrganizationName(QStringLiteral("sillage-test"));
    QCoreApplication::setApplicationName(QStringLiteral("test-filterpanel"));
    QSettings().clear();  // the saved filters live in the settings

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
    const auto combos = panel.findChildren<QComboBox*>();   // the saved filters, then the two year lists
    auto* from = combos.at(1);
    auto* to = combos.at(2);
    const auto setYear = [](QComboBox* box, int year) { box->setCurrentIndex(box->findData(year)); };
    const auto button = [&](const char* text) {
        for (auto* candidate : panel.findChildren<QPushButton*>())
            if (candidate->text() == text) return candidate;
        return static_cast<QPushButton*>(nullptr);
    };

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
    CHECK_EQ(from->count(), 4);       // "any", then 2019, 2020 and 2021 as a list
    CHECK_EQ(from->itemData(0).toInt(), 0);
    CHECK_EQ(from->itemText(1).toStdString(), std::string("2019"));
    CHECK_EQ(to->itemText(3).toStdString(), std::string("2021"));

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

    // Years: a limit is a limit only when a year is chosen; the first line is "no limit".
    setYear(from, 2020);
    setYear(to, 2020);
    f = panel.filter();
    CHECK(f.yearFrom && *f.yearFrom == 2020);
    CHECK(f.yearTo && *f.yearTo == 2020);
    CHECK_EQ(engine.count(f, Dim::Year).total, 1u);

    // Rebuilding the list (a new language, the same catalog) keeps what was checked.
    panel.setEngine(&engine);
    f = panel.filter();
    CHECK_EQ(f.categories.at(Dim::Camera)[0], std::string("FUJIFILM X-T5"));
    CHECK(f.yearFrom && *f.yearFrom == 2020);

    // The groups the person opened stay open, and the others closed, when the list is rebuilt (an indexing pass ends).
    topOf(tree, "Camera")->setExpanded(true);
    topOf(tree, "Flag")->setExpanded(false);
    panel.setEngine(&engine);
    CHECK(topOf(tree, "Camera")->isExpanded() && !topOf(tree, "Flag")->isExpanded());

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
    button("Clear filters")->click();
    f = panel.filter();
    CHECK(f.categories.empty());
    CHECK(!f.yearFrom.has_value());
    CHECK(!f.yearTo.has_value());

    // The unreadable files have their own box, always there, and it gives the engine's filter.
    {
        QTreeWidgetItem* state = topOf(tree, "File state");
        CHECK(state && state->childCount() == 1);
        state->child(0)->setCheckState(0, Qt::Checked);
        CHECK(panel.filter().categories.at(Dim::Unreadable) == std::vector<std::string>{"true"});
        state->child(0)->setCheckState(0, Qt::Unchecked);
    }

    // The Flag group always offers both boxes, even when no photo of the catalog carries the flag.
    DatasetBuilder plain;
    plain.add(shot("2020-01-01", "Canon EOS R"));
    Engine plainEngine;
    plainEngine.load(plain.build());
    panel.setEngine(&plainEngine);
    flag = topOf(tree, "Flag");
    CHECK(flag != nullptr);
    CHECK_EQ(flag->childCount(), 2);
    CHECK(flag->child(0)->text(0).contains("(0)") && flag->child(1)->text(0).contains("(0)"));
    panel.setEngine(&engine);

    // A filter kept by name comes back whole: the values it names, the years, and nothing else.
    Filter mine;
    mine.categories[Dim::Camera] = {"FUJIFILM X-T5"};
    mine.categories[Dim::Rejected] = {"true"};
    mine.yearFrom = 2020;
    QVariantMap keep;
    keep.insert("My cameras", QString::fromStdString(filterToJson(mine)));
    keep.insert("Broken", QStringLiteral("{\"filters\":{\"no_such\":[]}}"));
    QSettings().setValue("filters/saved", keep);
    FilterPanel second;
    second.setEngine(&engine);
    int secondChanges = 0;
    QObject::connect(&second, &FilterPanel::changed, [&] { ++secondChanges; });
    auto* secondSaved = second.findChildren<QComboBox*>().at(0);
    CHECK_EQ(secondSaved->count(), 3);                         // the title line, then the names in order
    CHECK_EQ(secondSaved->itemText(1).toStdString(), std::string("Broken"));
    CHECK_EQ(secondSaved->itemText(2).toStdString(), std::string("My cameras"));
    secondSaved->setCurrentIndex(2);
    emit secondSaved->activated(2);
    CHECK_EQ(secondChanges, 1);
    const Filter back = second.filter();
    CHECK_EQ(back.categories.at(Dim::Camera)[0], std::string("FUJIFILM X-T5"));
    CHECK(back.categories.count(Dim::Rejected) == 1);
    CHECK(back.yearFrom && *back.yearFrom == 2020 && !back.yearTo.has_value());
    CHECK(engine.count(back, Dim::Year).total == 1u);          // the same photos as the filter that was kept

    // A value the catalog no longer holds is named, never a crash, and the rest of the filter is still applied.
    Filter gone;
    gone.categories[Dim::Camera] = {"FUJIFILM X-T5", "Canon EOS 40D"};
    gone.yearFrom = 1999;
    gone.yearTo = 2021;
    const QStringList missing = second.setFilter(gone);
    CHECK_EQ(missing.size(), 2);
    CHECK(missing.contains(QStringLiteral("Camera: Canon EOS 40D")) && missing.contains(QStringLiteral("Year: 1999")));
    const Filter rest = second.filter();
    CHECK_EQ(rest.categories.at(Dim::Camera).size(), 1u);
    CHECK(!rest.yearFrom.has_value() && rest.yearTo && *rest.yearTo == 2021);
    // A focal length range shown in the boxes comes back as it went in, real or in 35 mm equivalent.
    Filter focal;
    focal.ranges[NumDim::FocalLength35] = {{199.5, 400.5, ""}};
    CHECK(second.setFilter(focal).isEmpty());
    const Filter shown = second.filter();
    CHECK(shown.ranges.count(NumDim::FocalLength35) == 1 && shown.ranges.count(NumDim::FocalLength) == 0);
    CHECK(shown.ranges.at(NumDim::FocalLength35)[0].min == 199.5 && shown.ranges.at(NumDim::FocalLength35)[0].max == 400.5);
    CHECK(second.setFilter(back).isEmpty());                   // a filter whose values all exist names nothing
    CHECK_EQ(FilterPanel::savedNames().size(), 2);
    // The cameras sit under their make when the catalog knows it: a make is a box that ticks its cameras, a camera with
    // no known make stays right under the title.
    {
        DatasetBuilder mb;
        for (const char* cam : {"X-T5", "X-T5", "X-T3"}) {
            Photo p = shot("2022-01-01", cam);
            p.make = Value<std::string>::known("Fujifilm");
            mb.add(p);
        }
        Photo canon = shot("2022-02-01", "EOS R");
        canon.make = Value<std::string>::known("Canon");
        mb.add(canon);
        mb.add(shot("2022-03-01", "Mystery"));
        Engine me;
        me.load(mb.build());
        FilterPanel mp;
        mp.setEngine(&me);
        auto* mt = mp.findChild<QTreeWidget*>();
        QTreeWidgetItem* cams = topOf(mt, "Camera");
        CHECK(cams != nullptr);
        QTreeWidgetItem* fuji = nullptr;
        QTreeWidgetItem* unknown = nullptr;
        for (int i = 0; i < cams->childCount(); ++i) {
            if (cams->child(i)->text(0).startsWith("Fujifilm")) fuji = cams->child(i);
            if (cams->child(i)->text(0).startsWith("Unknown make")) unknown = cams->child(i);
        }
        CHECK(fuji != nullptr && fuji->childCount() == 2);
        CHECK(fuji->text(0).contains("(3)"));                  // the photos of its two cameras
        CHECK(unknown != nullptr && unknown->childCount() == 1);   // "Mystery" has no make: under "Unknown make", last
        CHECK(cams->child(cams->childCount() - 1) == unknown);
        fuji->setCheckState(0, Qt::Checked);                   // ticking the make ticks its cameras
        const Filter fm = mp.filter();
        CHECK_EQ(fm.categories.at(Dim::Camera).size(), 2u);
        CHECK(me.count(fm, Dim::Year).total == 3u);
        CHECK(topOf(mt, "Camera")->text(0).contains("(2)"));   // the title counts cameras, not makes
        mp.reset();
        CHECK(mp.filter().categories.empty());
    }
    QSettings().clear();
    return TEST_RESULT();
}

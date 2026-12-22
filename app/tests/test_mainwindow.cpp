// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The real main window, offscreen: it opens a catalog with no photo at all (a new catalog), keeps the recent list,
// and has the menus and the exit button the program promises.
#include <QAction>
#include <QApplication>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QTabWidget>
#include <QSettings>

#include <cstdlib>
#include <QTemporaryDir>
#include <QToolButton>

#include "CatalogLocation.h"
#include "FilterPanel.h"
#include "IndexStrip.h"
#include "MainWindow.h"
#include "check.h"
#include "sillage/database.h"

using namespace sillage;
using namespace sillage::app;

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("sillage-test"));
    QCoreApplication::setApplicationName(QStringLiteral("test-mainwindow"));
    QSettings().clear();

    MainWindow window;
    window.show();

    // The menus: File, Index, View, Settings, Help, and an exit button in the corner of the bar.
    QStringList titles;
    for (QAction* a : window.menuBar()->actions()) titles << a->text();
    CHECK_EQ(titles.size(), 5);
    for (const char* title : {"&File", "&Index", "&View", "&Settings", "&Help"}) CHECK(titles.contains(QString::fromLatin1(title)));
    auto* quit = qobject_cast<QToolButton*>(window.menuBar()->cornerWidget(Qt::TopRightCorner));
    CHECK(quit != nullptr);
    // The icon alone, named by its tooltip.
    CHECK(quit && quit->text().isEmpty());
    CHECK(quit && !quit->icon().isNull());
    CHECK(quit && !quit->toolTip().isEmpty());
    const auto menuItems = [&](const QString& title) {
        QStringList list;
        for (QAction* a : window.menuBar()->actions()) {
            if (a->text() != title || !a->menu()) continue;
            for (QAction* item : a->menu()->actions()) {
                if (!item->isSeparator()) list << item->text();
            }
        }
        return list;
    };
    const auto action = [&](const QString& text) {
        for (QAction* a : window.findChildren<QAction*>()) {
            if (a->text() == text) return a;
        }
        return static_cast<QAction*>(nullptr);
    };
    const QStringList items = menuItems(QStringLiteral("&File"));
    CHECK(items.contains(QStringLiteral("&New catalog...")) && items.contains(QStringLiteral("&Open catalog...")));
    CHECK(items.contains(QStringLiteral("Open &recent")) && items.contains(QStringLiteral("Show the catalog in its &folder")));
    const QStringList index = menuItems(QStringLiteral("&Index"));
    for (const char* item : {"&Update the index", "&Reindex everything", "&Add and index folders...", "&Watched folders..."}) CHECK(index.contains(QString::fromLatin1(item)));
    const QStringList view = menuItems(QStringLiteral("&View"));
    for (const char* item : {"&Counts", "C&ross table", "&Data quality", "Co&mparison", "&Filters panel", "Reset the f&ilters", "Sa&ved filters"}) CHECK(view.contains(QString::fromLatin1(item)));

    // The band under every tab: the two ways to run a pass, and nothing in progress yet.
    auto* strip = window.findChild<IndexStrip*>();
    CHECK(strip != nullptr);
    CHECK(strip && !strip->running());
    QPushButton* update = nullptr;
    QPushButton* reindex = nullptr;
    for (QPushButton* b : strip->findChildren<QPushButton*>()) {
        if (b->text() == QStringLiteral("Update the index")) update = b;
        if (b->text() == QStringLiteral("Reindex everything")) reindex = b;
    }
    CHECK(update && reindex && update->isEnabled() && reindex->isEnabled());
    // Nothing needing a catalog is on offer before one is open.
    CHECK(!action(QStringLiteral("&Watched folders..."))->isEnabled());
    CHECK(!action(QStringLiteral("&Contexts from keywords..."))->isEnabled());
    CHECK(!action(QStringLiteral("Show the catalog in its &folder"))->isEnabled());

    // A new catalog holds no photo: it opens all the same, and counts nothing.
    QTemporaryDir dir;
    const QString path = dir.filePath("new.db");
    {
        std::string error;
        auto db = Database::open(path.toStdString(), Database::Mode::ReadWrite, &error);
        CHECK(db && db->migrate(&error));
    }
    CHECK(window.openCatalog(path));
    CHECK_EQ(recentCatalogs().size(), 1);
    CHECK(action(QStringLiteral("&Watched folders..."))->isEnabled());
    CHECK(action(QStringLiteral("&Contexts from keywords..."))->isEnabled());
    CHECK(action(QStringLiteral("Show the catalog in its &folder"))->isEnabled());

    // The menu View moves between the tabs and follows them; the filters panel goes with its menu entry, and is off on
    // the comparison (which has its own conditions).
    auto* tabs = window.findChild<QTabWidget*>();
    auto* filters = window.findChild<FilterPanel*>();
    CHECK(tabs && filters && filters->isVisible());
    action(QStringLiteral("C&ross table"))->trigger();
    CHECK_EQ(tabs->currentIndex(), 1);
    CHECK(action(QStringLiteral("C&ross table"))->isChecked());
    action(QStringLiteral("&Filters panel"))->trigger();
    CHECK(!filters->isVisible());
    action(QStringLiteral("&Filters panel"))->trigger();
    CHECK(filters->isVisible());
    action(QStringLiteral("Co&mparison"))->trigger();
    CHECK_EQ(tabs->currentIndex(), 5);
    CHECK(!filters->isVisible() && !action(QStringLiteral("&Filters panel"))->isEnabled());
    action(QStringLiteral("Fil&es"))->trigger();
    CHECK_EQ(tabs->currentIndex(), 4);
    CHECK(filters->isVisible());
    tabs->setCurrentIndex(0);   // from the tabs themselves: the menu follows
    CHECK(action(QStringLiteral("&Counts"))->isChecked() && filters->isVisible());
    CHECK_EQ(QSettings().value(QStringLiteral("lastCatalog")).toString().toStdString(), path.toStdString());

    // The filters kept by name are in the menu View, listed when it opens, and choosing one applies it.
    QMenu* savedMenu = nullptr;
    for (QAction* a : window.menuBar()->actions())
        if (a->menu()) for (QAction* item : a->menu()->actions())
            if (item->menu() && item->text() == QStringLiteral("Sa&ved filters")) savedMenu = item->menu();
    CHECK(savedMenu != nullptr);
    emit savedMenu->aboutToShow();
    CHECK(savedMenu->actions().size() == 1 && !savedMenu->actions().at(0)->isEnabled());   // nothing kept yet
    QSettings().setValue(QStringLiteral("filters/saved"), QVariantMap{{QStringLiteral("My filter"), QStringLiteral("{}")}});
    emit savedMenu->aboutToShow();
    CHECK(savedMenu->actions().size() == 1 && savedMenu->actions().at(0)->text() == QStringLiteral("My filter"));
    int applied = 0;
    QObject::connect(filters, &FilterPanel::changed, [&] { ++applied; });
    savedMenu->actions().at(0)->trigger();
    CHECK_EQ(applied, 1);
    QSettings().remove(QStringLiteral("filters/saved"));

    // The quit button closes the window, and the size it had comes back at the next start.
    window.resize(700, 480);   // below the 800x600 of the offscreen screen, which would clamp a larger one
    const QSize left = window.size();   // what the platform made of it (a layout may impose a minimum)
    CHECK(left.width() < 1100);
    quit->click();
    CHECK(!window.isVisible());
    CHECK(QSettings().contains(QStringLiteral("window/geometry")));
    MainWindow again;
    again.show();
    CHECK(std::abs(again.width() - left.width()) <= 20 && std::abs(again.height() - left.height()) <= 20);
    QSettings().clear();
    MainWindow first;
    first.show();
    CHECK_EQ(first.width(), 1100);   // no memory yet: the default size
    QSettings().clear();
    return TEST_RESULT();
}

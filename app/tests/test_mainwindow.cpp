// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The real main window, offscreen: it opens a catalog with no photo at all (a new catalog), keeps the recent list,
// and has the menus and the exit button the program promises.
#include <QAction>
#include <QApplication>
#include <QMenu>
#include <QMenuBar>
#include <QSettings>

#include <cstdlib>
#include <QTemporaryDir>
#include <QToolButton>

#include "CatalogLocation.h"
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

    // The menus: File, Settings, Help, and an exit button in the corner of the bar.
    QStringList titles;
    for (QAction* a : window.menuBar()->actions()) titles << a->text();
    CHECK_EQ(titles.size(), 3);
    CHECK(titles.contains(QStringLiteral("&File")) && titles.contains(QStringLiteral("&Settings")) && titles.contains(QStringLiteral("&Help")));
    auto* quit = qobject_cast<QToolButton*>(window.menuBar()->cornerWidget(Qt::TopRightCorner));
    CHECK(quit != nullptr);
    // The icon alone, named by its tooltip.
    CHECK(quit && quit->text().isEmpty());
    CHECK(quit && !quit->icon().isNull());
    CHECK(quit && !quit->toolTip().isEmpty());
    QMenu* file = nullptr;
    for (QAction* a : window.menuBar()->actions()) {
        if (a->text() == QStringLiteral("&File")) file = a->menu();
    }
    QStringList items;
    for (QAction* a : file->actions()) {
        if (!a->isSeparator()) items << a->text();
    }
    CHECK(items.contains(QStringLiteral("&New catalog...")) && items.contains(QStringLiteral("&Open catalog...")));
    CHECK(items.contains(QStringLiteral("Open &recent")) && items.contains(QStringLiteral("&Index photos...")));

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
    CHECK_EQ(QSettings().value(QStringLiteral("lastCatalog")).toString().toStdString(), path.toStdString());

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

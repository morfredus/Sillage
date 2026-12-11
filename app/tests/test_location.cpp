// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Where the catalogs live: the default next to the program, the person's choice, and the list of recent catalogs.
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>

#include "CatalogLocation.h"
#include "check.h"

using namespace sillage::app;

namespace {
QString touch(const QDir& dir, const QString& name) {
    const QString path = dir.filePath(name);
    QFile f(path);
    if (f.open(QIODevice::WriteOnly)) f.write("x");
    return path;
}
}  // namespace

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("sillage-test"));
    QCoreApplication::setApplicationName(QStringLiteral("test-location"));
    QSettings().clear();

    // The program's own folder is writable here (a build folder): the catalogs go next to it.
    CHECK_EQ(defaultCatalogDirectory().toStdString(), (QDir::cleanPath(QCoreApplication::applicationDirPath()) + "/catalog").toStdString());
    CHECK_EQ(catalogDirectory().toStdString(), defaultCatalogDirectory().toStdString());
    CHECK(defaultCatalogPath().endsWith(QStringLiteral("/catalog/sillage.db")));

    // A choice wins; an empty one goes back to the default.
    QTemporaryDir chosen;
    setCatalogDirectory(chosen.path());
    CHECK_EQ(catalogDirectory().toStdString(), QDir::cleanPath(chosen.path()).toStdString());
    CHECK_EQ(defaultCatalogPath().toStdString(), (QDir::cleanPath(chosen.path()) + "/sillage.db").toStdString());
    setCatalogDirectory(QStringLiteral("  "));
    CHECK_EQ(catalogDirectory().toStdString(), defaultCatalogDirectory().toStdString());

    // Recent catalogs: newest first, no duplicates, gone files left out, at most eight.
    QTemporaryDir dir;
    const QDir d(dir.path());
    const QString a = touch(d, "a.db"), b = touch(d, "b.db"), c = touch(d, "c.db");
    CHECK(recentCatalogs().isEmpty());
    rememberCatalog(a);
    rememberCatalog(b);
    rememberCatalog(c);
    rememberCatalog(a);
    CHECK_EQ(recentCatalogs().size(), 3);
    CHECK_EQ(recentCatalogs()[0].toStdString(), QDir::cleanPath(a).toStdString());
    CHECK_EQ(recentCatalogs()[1].toStdString(), QDir::cleanPath(c).toStdString());
    QFile::remove(b);
    CHECK_EQ(recentCatalogs().size(), 2);
    for (int i = 0; i < 12; ++i) rememberCatalog(touch(d, QStringLiteral("n%1.db").arg(i)));
    CHECK_EQ(recentCatalogs().size(), 8);
    CHECK(recentCatalogs()[0].endsWith(QStringLiteral("n11.db")));

    QSettings().clear();
    return TEST_RESULT();
}

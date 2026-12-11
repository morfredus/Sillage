// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Where the catalogs live, and the ones opened lately.
#pragma once

#include <QString>
#include <QStringList>

namespace sillage::app {

// Next to the program (a `catalog` folder) when that place can be written: a copy of the program in a folder of
// its own then carries its catalogs along. Otherwise (an install in Program Files or /usr) the person's own data
// folder. Nothing is created here.
QString defaultCatalogDirectory();

// The folder the person chose, else the default one.
QString catalogDirectory();
// An empty folder goes back to the default. The folder is not created here.
void setCatalogDirectory(const QString& directory);

// `sillage.db` in the catalog folder: the catalog a first launch creates.
QString defaultCatalogPath();

// Catalogs opened lately, newest first. Files that no longer exist are left out.
QStringList recentCatalogs();
void rememberCatalog(const QString& path);

}  // namespace sillage::app

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "CatalogLocation.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

namespace sillage::app {

namespace {
constexpr int kRecentMax = 8;
const QString kDirKey = QStringLiteral("catalogDir");
const QString kRecentKey = QStringLiteral("recentCatalogs");
}  // namespace

QString defaultCatalogDirectory() {
    const QString beside = QCoreApplication::applicationDirPath() + QStringLiteral("/catalog");
    const QFileInfo existing(beside);
    // An existing folder must be writable; else the program's own folder must allow creating one.
    const bool usable = existing.exists() ? existing.isDir() && existing.isWritable() : QFileInfo(QCoreApplication::applicationDirPath()).isWritable();
    if (usable) return QDir::cleanPath(beside);
    return QDir::cleanPath(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/catalog"));
}

QString catalogDirectory() {
    const QString chosen = QSettings().value(kDirKey).toString();
    return chosen.isEmpty() ? defaultCatalogDirectory() : QDir::cleanPath(chosen);
}

void setCatalogDirectory(const QString& directory) {
    QSettings settings;
    if (directory.trimmed().isEmpty()) settings.remove(kDirKey);
    else settings.setValue(kDirKey, QDir::cleanPath(directory));
}

QString defaultCatalogPath() { return catalogDirectory() + QStringLiteral("/sillage.db"); }

QStringList recentCatalogs() {
    QStringList out;
    for (const QString& path : QSettings().value(kRecentKey).toStringList()) {
        if (QFileInfo::exists(path)) out << path;
    }
    return out;
}

void rememberCatalog(const QString& path) {
    QStringList list = QSettings().value(kRecentKey).toStringList();
    const QString clean = QDir::cleanPath(path);
    list.removeAll(clean);
    list.prepend(clean);
    while (list.size() > kRecentMax) list.removeLast();
    QSettings().setValue(kRecentKey, list);
}

}  // namespace sillage::app

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// A path between the window and the engine. The engine says how it keeps a path (the same on every interface); the window
// only shows it the way the system writes it and compares by the engine's own spelling.
#pragma once

#include <QDir>
#include <QString>

#include <string>

#include "sillage/scanner.h"

namespace sillage::app {

// The text the engine keeps for a folder or a file the window was given.
inline std::string enginePath(const QString& path) { return normalizedPath(path.toStdString()); }

// What the person reads: the separators of their system.
inline QString shownPath(const std::string& path) { return QDir::toNativeSeparators(QString::fromStdString(path)); }

// The same place, whatever the way it was written (and whatever the case of the names on Windows).
inline bool samePath(const QString& a, const QString& b) {
    const QString x = QString::fromStdString(enginePath(a)), y = QString::fromStdString(enginePath(b));
#ifdef Q_OS_WIN
    return x.compare(y, Qt::CaseInsensitive) == 0;
#else
    return x == y;
#endif
}

}  // namespace sillage::app

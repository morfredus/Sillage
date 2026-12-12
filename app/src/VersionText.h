// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// How the version is written in the title bar and in the About window. Header only, no window, so a test reads it.
#pragma once

#include <QString>

namespace sillage::app {

// A beta or a release candidate carries a "-" in its version; a final version does not.
inline bool isPreRelease(const QString& version) { return version.contains(QLatin1Char('-')); }

// The title bar: "Sillage 0.10.0" for a final version, "Sillage 0.10.0-beta.5 (build 1a2b3c4d)" for a beta or a candidate,
// so that two people comparing a pre-release know whether they run the same program.
inline QString titleWithVersion(const QString& version, const QString& build) {
    QString title = QStringLiteral("Sillage %1").arg(version);
    if (isPreRelease(version) && !build.isEmpty()) title += QStringLiteral(" (build %1)").arg(build);
    return title;
}

}  // namespace sillage::app

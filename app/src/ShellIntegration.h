// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// "Add to sillage" in the file manager's right-click menu on a folder. Per person, never system-wide: Windows writes
// under HKEY_CURRENT_USER (no administrator rights), Linux writes a script for Nautilus and a service menu for Dolphin
// in the person's own folders. Removing it takes exactly what installing wrote.
#pragma once

#include <QString>

namespace sillage::app {

// Where things are written. The defaults are the real ones; a test points them to a throwaway place.
struct ShellPlaces {
    QString registryRoot = QStringLiteral("HKEY_CURRENT_USER\\Software\\Classes");  // Windows
    QString home;                                                                    // Linux: empty means the person's home
};

// Windows and Linux only; elsewhere the settings do not offer it.
bool shellIntegrationSupported();
bool shellIntegrationInstalled(const ShellPlaces& places = {});
// `executable` is the program the menu entry starts. `label` is the text of the entry.
bool installShellIntegration(const QString& executable, const QString& label, const ShellPlaces& places, QString* error);
bool removeShellIntegration(const ShellPlaces& places, QString* error);

}  // namespace sillage::app

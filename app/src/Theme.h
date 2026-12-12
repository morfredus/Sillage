// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The look of the program: follow the system, or force the light or the dark one. Forcing uses the Fusion style with a
// palette of its own, on every platform and every Qt 6 version (the floor is 6.4); following the system gives back the
// style and the palette the program started with. The charts draw with the palette, so they follow.
#pragma once

#include <QString>

namespace sillage::app {

// "system" (default), "light" or "dark".
QString savedTheme();

// Applies the theme and remembers it. An unknown code is taken as "system". Needs a QApplication.
void applyTheme(const QString& code);

}  // namespace sillage::app

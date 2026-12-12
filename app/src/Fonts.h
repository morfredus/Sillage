// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The font of the whole program: the system one, or a family and a size chosen in the settings. A choice is applied at
// once to every window, so the settings can preview it while the person is still picking.
#pragma once

#include <QFont>
#include <QString>

namespace sillage::app {

// An empty family and a size of 0 mean "what the system gives".
struct FontChoice {
    QString family;
    int pointSize = 0;
    bool operator==(const FontChoice& other) const { return family == other.family && pointSize == other.pointSize; }
};

// The font the program started with. The first call must come before any choice is applied.
QFont systemFont();

FontChoice savedFont();
void saveFont(const FontChoice& choice);

// Applies a choice to the whole program without remembering it. Needs a QApplication.
void applyFont(const FontChoice& choice);

}  // namespace sillage::app

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "Fonts.h"

#include <QApplication>
#include <QSettings>

namespace sillage::app {

QFont systemFont() {
    static const QFont start = QApplication::font();
    return start;
}

FontChoice savedFont() {
    const QSettings settings;
    return {settings.value(QStringLiteral("font/family")).toString(), std::max(0, settings.value(QStringLiteral("font/size")).toInt())};
}

void saveFont(const FontChoice& choice) {
    QSettings settings;
    settings.setValue(QStringLiteral("font/family"), choice.family);
    settings.setValue(QStringLiteral("font/size"), choice.pointSize);
}

void applyFont(const FontChoice& choice) {
    QFont font = systemFont();  // read before anything is changed
    if (!choice.family.isEmpty()) font.setFamily(choice.family);
    if (choice.pointSize > 0) font.setPointSize(choice.pointSize);
    QApplication::setFont(font);
}

}  // namespace sillage::app

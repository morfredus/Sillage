// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "Theme.h"

#include <QApplication>
#include <QPalette>
#include <QSettings>
#include <QStyle>
#include <QStyleFactory>

namespace sillage::app {

namespace {

QPalette lightPalette() {
    QPalette p;
    p.setColor(QPalette::Window, QColor(240, 240, 240));
    p.setColor(QPalette::WindowText, Qt::black);
    p.setColor(QPalette::Base, Qt::white);
    p.setColor(QPalette::AlternateBase, QColor(246, 246, 246));
    p.setColor(QPalette::ToolTipBase, QColor(255, 255, 220));
    p.setColor(QPalette::ToolTipText, Qt::black);
    p.setColor(QPalette::Text, Qt::black);
    p.setColor(QPalette::Button, QColor(240, 240, 240));
    p.setColor(QPalette::ButtonText, Qt::black);
    p.setColor(QPalette::BrightText, Qt::red);
    p.setColor(QPalette::Link, QColor(11, 87, 208));
    p.setColor(QPalette::Highlight, QColor(48, 140, 198));
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Disabled, QPalette::Text, QColor(130, 130, 130));
    p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(130, 130, 130));
    p.setColor(QPalette::Disabled, QPalette::WindowText, QColor(130, 130, 130));
    return p;
}

QPalette darkPalette() {
    const QColor window(45, 45, 48), base(30, 30, 32), text(235, 235, 235), dim(127, 127, 127);
    QPalette p;
    p.setColor(QPalette::Window, window);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, base);
    p.setColor(QPalette::AlternateBase, window);
    p.setColor(QPalette::ToolTipBase, window);
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::Button, window);
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::BrightText, QColor(255, 90, 90));
    p.setColor(QPalette::Link, QColor(90, 160, 240));
    p.setColor(QPalette::Highlight, QColor(42, 130, 218));
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::PlaceholderText, dim);
    p.setColor(QPalette::Disabled, QPalette::Text, dim);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, dim);
    p.setColor(QPalette::Disabled, QPalette::WindowText, dim);
    return p;
}

// What the program started with: the style of the platform and its palette, to give back for "system".
struct Original {
    QString style;
    QPalette palette;
};
const Original& original() {
    static const Original o{QApplication::style()->objectName(), QApplication::palette()};
    return o;
}

QString clean(const QString& code) { return code == QLatin1String("light") || code == QLatin1String("dark") ? code : QStringLiteral("system"); }

}  // namespace

QString savedTheme() { return clean(QSettings().value(QStringLiteral("theme")).toString()); }

void applyTheme(const QString& requested) {
    const QString code = clean(requested);
    const Original& start = original();  // read before anything is changed
    if (code == QLatin1String("system")) {
        if (QApplication::style()->objectName() != start.style) QApplication::setStyle(QStyleFactory::create(start.style));
        QApplication::setPalette(start.palette);
    } else {
        QApplication::setStyle(QStringLiteral("Fusion"));
        QApplication::setPalette(code == QLatin1String("dark") ? darkPalette() : lightPalette());
    }
    QSettings().setValue(QStringLiteral("theme"), code);
}

}  // namespace sillage::app

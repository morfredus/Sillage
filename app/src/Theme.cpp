// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "Theme.h"

#include <QApplication>
#include <algorithm>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QProxyStyle>
#include <QSettings>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleOption>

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
    const QColor window(45, 45, 48), base(30, 30, 32), text(235, 235, 235), dim(127, 127, 127), hint(160, 160, 165);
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
    p.setColor(QPalette::PlaceholderText, hint);
    p.setColor(QPalette::Disabled, QPalette::Text, dim);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, dim);
    p.setColor(QPalette::Disabled, QPalette::WindowText, dim);
    return p;
}

// Fusion draws the edge of a box from the window colour made a little darker: on a dark window that is the colour of the
// box itself, and a check box, in a list or alone, disappears. The dark theme draws the box and its mark itself, with the
// colours of the palette, and leaves everything else to Fusion.
class DarkStyle : public QProxyStyle {
public:
    explicit DarkStyle(const QString& base = QStringLiteral("Fusion")) : QProxyStyle(base) { setObjectName(QStringLiteral("sillage-dark")); }

    void drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const override {
        if (element == PE_PanelLineEdit) {  // Fusion's edge is lost on a dark window: a search box must show where it is
            QProxyStyle::drawPrimitive(element, option, painter, widget);
            if (const auto* frame = qstyleoption_cast<const QStyleOptionFrame*>(option); frame && frame->lineWidth > 0) {
                QColor edge = option->palette.color(QPalette::WindowText);
                edge.setAlpha(option->state & State_HasFocus ? 255 : 130);
                painter->save();
                painter->setRenderHint(QPainter::Antialiasing);
                painter->setPen(QPen(option->state & State_HasFocus ? option->palette.color(QPalette::Highlight) : edge, 1.2));
                painter->setBrush(Qt::NoBrush);
                painter->drawRoundedRect(QRectF(option->rect).adjusted(0.5, 0.5, -0.5, -0.5), 3, 3);
                painter->restore();
            }
            return;
        }
        if (element != PE_IndicatorCheckBox && element != PE_IndicatorItemViewItemCheck) {
            QProxyStyle::drawPrimitive(element, option, painter, widget);
            return;
        }
        const bool enabled = option->state & State_Enabled;
        const QPalette::ColorGroup group = enabled ? QPalette::Active : QPalette::Disabled;
        const QPalette& pal = option->palette;
        const bool on = option->state & State_On, partial = option->state & State_NoChange;
        const int side = std::min(option->rect.width(), option->rect.height());
        const QPointF middle = QRectF(option->rect).center();
        const QRectF box = QRectF(middle.x() - side / 2.0, middle.y() - side / 2.0, side, side).adjusted(0.5, 0.5, -0.5, -0.5);

        QColor edge = pal.color(group, QPalette::WindowText);
        edge.setAlpha(enabled ? 190 : 90);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(QPen(edge, 1.2));
        painter->setBrush((on || partial) && enabled ? pal.color(group, QPalette::Highlight) : pal.color(group, QPalette::Base));
        painter->drawRoundedRect(box, 2.5, 2.5);
        if (on || partial) {
            painter->setPen(QPen(pal.color(group, QPalette::HighlightedText), std::max(1.6, side / 8.0), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            QPainterPath mark;
            if (partial) {
                mark.moveTo(box.left() + box.width() * 0.28, box.center().y());
                mark.lineTo(box.left() + box.width() * 0.72, box.center().y());
            } else {
                mark.moveTo(box.left() + box.width() * 0.24, box.top() + box.height() * 0.54);
                mark.lineTo(box.left() + box.width() * 0.43, box.top() + box.height() * 0.73);
                mark.lineTo(box.left() + box.width() * 0.78, box.top() + box.height() * 0.28);
            }
            painter->setBrush(Qt::NoBrush);
            painter->drawPath(mark);
        }
        painter->restore();
    }
};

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
        // A dark system palette (Flatpak, Linux dark themes) has the same invisible check boxes as the dark theme.
        if (start.palette.color(QPalette::Window).lightness() < 128) QApplication::setStyle(new DarkStyle(start.style));
        else if (QApplication::style()->objectName() != start.style) QApplication::setStyle(QStyleFactory::create(start.style));
        QApplication::setPalette(start.palette);
    } else if (code == QLatin1String("dark")) {
        QApplication::setStyle(new DarkStyle);
        QApplication::setPalette(darkPalette());
    } else {
        QApplication::setStyle(QStringLiteral("Fusion"));
        QApplication::setPalette(lightPalette());
    }
    QSettings().setValue(QStringLiteral("theme"), code);
}

}  // namespace sillage::app

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "BarChart.h"

#include <algorithm>

#include <QFontMetrics>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>

namespace sillage::app {

namespace {

constexpr int kMargin = 8;
constexpr int kGap = 8;
constexpr int kBarPadding = 3;

QString valueText(qint64 value) { return QLocale().toString(value); }

}  // namespace

BarLayout layoutBars(const QRect& area, const QFontMetrics& metrics, const QVector<Bar>& bars) {
    BarLayout out;
    out.rowHeight = metrics.height() + 2 * kBarPadding;
    out.height = bars.size() * out.rowHeight + 2 * kMargin;

    int labelWidth = 0, valueWidth = 0;
    qint64 biggest = 0;
    for (const Bar& b : bars) {
        // One pixel more: the advance is rounded down where fonts have fractional widths, and the widest label would be cut.
        labelWidth = std::max(labelWidth, metrics.horizontalAdvance(b.label) + 1);
        valueWidth = std::max(valueWidth, metrics.horizontalAdvance(valueText(b.value)));
        biggest = std::max(biggest, b.value);
    }
    const int inner = area.width() - 2 * kMargin;
    labelWidth = std::min(labelWidth, inner * 35 / 100);  // a long name is cut, never allowed to push the bars away
    const int barsLeft = area.left() + kMargin + labelWidth + kGap;
    const int barsWidth = std::max(0, area.right() - kMargin - valueWidth - kGap - barsLeft);

    int y = area.top() + kMargin;
    for (const Bar& b : bars) {
        out.labels.append(QRect(area.left() + kMargin, y, labelWidth, out.rowHeight));
        // A bar is as long as its value compared with the biggest; a value above zero always shows.
        const int w = biggest > 0 ? static_cast<int>(static_cast<double>(b.value) / static_cast<double>(biggest) * barsWidth) : 0;
        out.bars.append(QRect(barsLeft, y + kBarPadding, b.value > 0 ? std::max(w, 1) : 0, out.rowHeight - 2 * kBarPadding));
        out.values.append(QRect(barsLeft + std::max(w, 0) + kGap, y, valueWidth, out.rowHeight));
        y += out.rowHeight;
    }
    return out;
}

void paintBars(QPainter& painter, const QRect& area, const QPalette& palette, const QVector<Bar>& bars) {
    painter.fillRect(area, palette.color(QPalette::Base));
    const BarLayout layout = layoutBars(area, painter.fontMetrics(), bars);
    painter.setPen(palette.color(QPalette::Text));
    for (int i = 0; i < bars.size(); ++i) {
        const QString label = painter.fontMetrics().elidedText(bars[i].label, Qt::ElideRight, layout.labels[i].width());
        painter.drawText(layout.labels[i], Qt::AlignVCenter | Qt::AlignLeft, label);
        painter.fillRect(layout.bars[i], palette.color(QPalette::Highlight));
        painter.drawText(layout.values[i], Qt::AlignVCenter | Qt::AlignLeft, valueText(bars[i].value));
    }
}

BarChart::BarChart(QWidget* parent) : QWidget(parent) { setAutoFillBackground(true); }

void BarChart::setBars(QVector<Bar> bars) {
    bars_ = std::move(bars);
    const bool clickable = std::any_of(bars_.cbegin(), bars_.cend(), [](const Bar& b) { return static_cast<bool>(b.keeps); });
    if (clickable) setCursor(Qt::PointingHandCursor);
    else unsetCursor();
    updateGeometry();
    update();
}

QSize BarChart::sizeHint() const {
    return QSize(480, layoutBars(QRect(0, 0, 480, 0), fontMetrics(), bars_).height);
}

QSize BarChart::minimumSizeHint() const { return QSize(240, sizeHint().height()); }

void BarChart::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) return;
    const BarLayout layout = layoutBars(rect(), fontMetrics(), bars_);
    const int y = event->position().toPoint().y();
    for (int i = 0; i < bars_.size(); ++i) {
        if (y >= layout.labels[i].top() && y <= layout.labels[i].bottom() && bars_[i].keeps) {
            emit clicked(i);
            return;
        }
    }
}

void BarChart::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    paintBars(painter, rect(), palette(), bars_);
}

}  // namespace sillage::app

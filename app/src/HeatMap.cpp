// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "HeatMap.h"

#include <algorithm>
#include <cmath>

#include <QFontMetrics>
#include <QHelpEvent>
#include <QPainter>
#include <QToolTip>

namespace sillage::app {

namespace {

constexpr int kMargin = 8;
constexpr int kPad = 4;
constexpr int kMaxRowLabel = 220;
constexpr int kMaxColLabel = 150;

}  // namespace

HeatLayout layoutHeat(const QFontMetrics& metrics, const HeatData& data) {
    HeatLayout out;
    const int rows = data.rows.size(), cols = data.cols.size();
    out.cellHeight = metrics.height() + 2 * kPad;

    int textWidth = metrics.height();
    for (const HeatCell& c : data.cells) textWidth = std::max(textWidth, metrics.horizontalAdvance(c.text));
    out.cellWidth = textWidth + 2 * kPad;

    int rowLabelWidth = 0, colLabelHeight = 0;
    for (const QString& r : data.rows) rowLabelWidth = std::max(rowLabelWidth, metrics.horizontalAdvance(r));
    for (const QString& c : data.cols) colLabelHeight = std::max(colLabelHeight, metrics.horizontalAdvance(c));
    rowLabelWidth = std::min(rowLabelWidth, kMaxRowLabel);
    colLabelHeight = std::min(colLabelHeight, kMaxColLabel);

    const int left = kMargin + rowLabelWidth + kPad;
    const int top = kMargin + colLabelHeight + kPad;
    for (int r = 0; r < rows; ++r)
        out.rowLabels.append(QRect(kMargin, top + r * out.cellHeight, rowLabelWidth, out.cellHeight));
    for (int c = 0; c < cols; ++c)
        out.colLabels.append(QRect(left + c * out.cellWidth, kMargin, out.cellWidth, colLabelHeight));
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < cols; ++c)
            out.cells.append(QRect(left + c * out.cellWidth, top + r * out.cellHeight, out.cellWidth, out.cellHeight));
    out.size = QSize(left + cols * out.cellWidth + kMargin, top + rows * out.cellHeight + kMargin);
    return out;
}

QColor heatColor(double ratio, const QPalette& palette) {
    const double r = std::clamp(ratio, 0.0, 1.0);
    const QColor base = palette.color(QPalette::Base), strong = palette.color(QPalette::Highlight);
    // Never fully the base colour: a small value must still be told from a cell with no data.
    const double mix = 0.08 + 0.92 * r;
    const auto channel = [mix](int from, int to) { return static_cast<int>(std::lround(from + (to - from) * mix)); };
    return QColor(channel(base.red(), strong.red()), channel(base.green(), strong.green()), channel(base.blue(), strong.blue()));
}

void paintHeat(QPainter& painter, const QPalette& palette, const HeatData& data) {
    painter.fillRect(painter.viewport(), palette.color(QPalette::Base));
    const HeatLayout layout = layoutHeat(painter.fontMetrics(), data);

    double biggest = 0;
    for (const HeatCell& c : data.cells)
        if (c.value) biggest = std::max(biggest, *c.value);

    painter.setPen(palette.color(QPalette::Text));
    for (int r = 0; r < data.rows.size(); ++r)
        painter.drawText(layout.rowLabels[r], Qt::AlignVCenter | Qt::AlignRight,
                         painter.fontMetrics().elidedText(data.rows[r], Qt::ElideRight, layout.rowLabels[r].width()));
    for (int c = 0; c < data.cols.size(); ++c) {
        const QRect box = layout.colLabels[c];
        painter.save();
        // Written upwards from the bottom of its box, so a long name takes height, not width.
        painter.translate(box.left() + (box.width() + painter.fontMetrics().ascent() - painter.fontMetrics().descent()) / 2, box.bottom());
        painter.rotate(-90);
        painter.drawText(0, 0, painter.fontMetrics().elidedText(data.cols[c], Qt::ElideRight, box.height()));
        painter.restore();
    }

    for (int i = 0; i < data.cells.size(); ++i) {
        const HeatCell& cell = data.cells[i];
        const QRect rect = layout.cells[i];
        if (!cell.value) {
            painter.fillRect(rect, QBrush(palette.color(QPalette::Mid), Qt::BDiagPattern));
            continue;
        }
        const QColor fill = heatColor(biggest > 0 ? *cell.value / biggest : 0.0, palette);
        painter.fillRect(rect, fill);
        painter.setPen(fill.lightness() < 128 ? Qt::white : Qt::black);
        painter.drawText(rect, Qt::AlignCenter, cell.text);
    }
}

HeatMap::HeatMap(QWidget* parent) : QWidget(parent) {
    setAutoFillBackground(true);
    setMouseTracking(true);
}

void HeatMap::setData(HeatData values) {
    data_ = std::move(values);
    adjustSize();  // inside a scroll area nothing else resizes it
    updateGeometry();
    update();
}

QSize HeatMap::sizeHint() const { return layoutHeat(fontMetrics(), data_).size; }

void HeatMap::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    paintHeat(painter, palette(), data_);
}

bool HeatMap::event(QEvent* event) {
    if (event->type() != QEvent::ToolTip) return QWidget::event(event);
    const auto* help = static_cast<QHelpEvent*>(event);
    const HeatLayout layout = layoutHeat(fontMetrics(), data_);
    for (int i = 0; i < layout.cells.size(); ++i) {
        if (!layout.cells[i].contains(help->pos())) continue;
        const int cols = data_.cols.size();
        QToolTip::showText(help->globalPos(), tr("%1 / %2: %3 photos").arg(data_.rows[i / cols], data_.cols[i % cols]).arg(data_.cells[i].photos));
        return true;
    }
    QToolTip::hideText();
    return true;
}

}  // namespace sillage::app

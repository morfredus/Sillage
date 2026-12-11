// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <optional>

#include <QPalette>
#include <QRect>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QWidget>

namespace sillage::app {

struct HeatCell {
    std::optional<double> value;  // what sets the colour; nothing when the information is missing
    QString text;                 // the value as a person reads it
    qint64 photos = 0;            // for the tooltip
};

struct HeatData {
    QStringList rows, cols;
    QVector<HeatCell> cells;  // row-major, rows.size() * cols.size()
};

// Where each part goes. The size comes from the content, so a big matrix scrolls instead of shrinking.
struct HeatLayout {
    QVector<QRect> rowLabels, colLabels, cells;  // cells in the order of HeatData::cells
    int cellWidth = 0, cellHeight = 0;
    QSize size;
};

HeatLayout layoutHeat(const QFontMetrics& metrics, const HeatData& data);

// Paler for a small value, the colour of the highlight for the biggest. A missing value is hatched, never drawn as zero.
QColor heatColor(double ratio, const QPalette& palette);
void paintHeat(QPainter& painter, const QPalette& palette, const HeatData& data);

class HeatMap : public QWidget {
    Q_OBJECT
public:
    explicit HeatMap(QWidget* parent = nullptr);
    void setData(HeatData values);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;
    bool event(QEvent* event) override;

private:
    HeatData data_;
};

}  // namespace sillage::app

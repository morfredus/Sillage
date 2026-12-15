// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <QPalette>
#include <QRect>
#include <QString>
#include <QVector>
#include <QWidget>

namespace sillage::app {

struct Bar {
    QString label;
    qint64 value = 0;
};

// Where each part of a horizontal bar chart goes inside `area`. Computed apart from the painting so a test can
// check the proportions without looking at pixels.
struct BarLayout {
    QVector<QRect> labels, bars, values;
    int rowHeight = 0;
    int height = 0;  // what the whole chart needs
};

BarLayout layoutBars(const QRect& area, const QFontMetrics& metrics, const QVector<Bar>& bars);
void paintBars(QPainter& painter, const QRect& area, const QPalette& palette, const QVector<Bar>& bars);

// One row per bar: the label, a bar as long as its value compared with the biggest, and the value. The colours
// come from the palette, so the chart follows a light or a dark theme.
class BarChart : public QWidget {
    Q_OBJECT
public:
    explicit BarChart(QWidget* parent = nullptr);
    void setBars(QVector<Bar> bars);
    const QVector<Bar>& bars() const { return bars_; }
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QVector<Bar> bars_;
};

}  // namespace sillage::app

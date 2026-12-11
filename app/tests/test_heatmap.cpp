// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The heat map: where the cells go, the colour of a value, and a missing value that is never drawn as zero.
#include <QGuiApplication>
#include <QImage>
#include <QPainter>

#include "HeatMap.h"
#include "check.h"

using namespace sillage::app;

namespace {

HeatCell cell(double v, const char* text) {
    HeatCell c;
    c.value = v;
    c.text = text;
    c.photos = static_cast<qint64>(v);
    return c;
}

}  // namespace

int main(int argc, char** argv) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    const QFontMetrics metrics{QFont()};

    // Two rows, three columns; the last cell has no value.
    HeatData data;
    data.rows = {"A", "B"};
    data.cols = {"2019", "2020", "2021"};
    data.cells = {cell(10, "10"), cell(5, "5"), cell(1, "1"), cell(0, "0"), cell(8, "8"), HeatCell{}};

    const HeatLayout layout = layoutHeat(metrics, data);
    CHECK_EQ(layout.cells.size(), 6);
    CHECK_EQ(layout.rowLabels.size(), 2);
    CHECK_EQ(layout.colLabels.size(), 3);
    // Row-major, on a regular grid.
    CHECK_EQ(layout.cells[0].top(), layout.cells[1].top());
    CHECK_EQ(layout.cells[0].left(), layout.cells[3].left());
    CHECK_EQ(layout.cells[1].left(), layout.cells[0].left() + layout.cellWidth);
    CHECK_EQ(layout.cells[3].top(), layout.cells[0].top() + layout.cellHeight);
    CHECK(layout.size.width() >= layout.cells[2].right());
    CHECK(layout.size.height() >= layout.cells[5].bottom());
    // The labels sit beside and above the grid, never over it.
    CHECK(layout.rowLabels[0].right() < layout.cells[0].left());
    CHECK(layout.colLabels[0].bottom() < layout.cells[0].top());

    // An empty matrix still has a size and no cell.
    CHECK(layoutHeat(metrics, HeatData{}).cells.isEmpty());

    // Colours: the biggest value takes the highlight, a small one is paler, and none is the base colour.
    QPalette palette;
    palette.setColor(QPalette::Base, Qt::white);
    palette.setColor(QPalette::Highlight, QColor(0, 0, 200));
    CHECK(heatColor(1.0, palette) == QColor(0, 0, 200));
    CHECK(heatColor(0.0, palette) != QColor(Qt::white));
    CHECK(heatColor(0.5, palette).red() > heatColor(1.0, palette).red());
    CHECK(heatColor(0.5, palette).red() < heatColor(0.1, palette).red());
    CHECK(heatColor(7.0, palette) == heatColor(1.0, palette));  // out of range is held back

    // Drawn: the biggest cell is the highlight, a zero is a real value (pale), the missing one is hatched.
    QImage image(layout.size, QImage::Format_ARGB32);
    {
        QPainter painter(&image);
        paintHeat(painter, palette, data);
    }
    const auto at = [&](int i, int dx, int dy) { return image.pixelColor(layout.cells[i].topLeft() + QPoint(dx, dy)); };
    CHECK(at(0, 1, 1) == QColor(0, 0, 200));
    CHECK(at(3, 1, 1) == heatColor(0.0, palette));
    CHECK(at(3, 1, 1) != QColor(Qt::white));
    // The hatching is not a flat fill: two corners of the cell differ in at least one of two rows.
    bool flat = true;
    for (int y = 0; y < 8 && flat; ++y)
        for (int x = 1; x < 8; ++x)
            if (at(5, x, y) != at(5, 0, 0)) {
                flat = false;
                break;
            }
    CHECK(!flat);
    CHECK(at(5, 1, 1) != QColor(0, 0, 200));
    return TEST_RESULT();
}

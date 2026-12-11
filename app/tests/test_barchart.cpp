// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The bar chart: proportions of the bars, what is cut, and what is really drawn.
#include <QGuiApplication>
#include <QImage>
#include <QPainter>

#include "BarChart.h"
#include "check.h"

using namespace sillage::app;

int main(int argc, char** argv) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    QFont font;
    const QFontMetrics metrics(font);

    // A bar is as long as its value compared with the biggest.
    const QVector<Bar> bars{{"Camera A", 1000}, {"Camera B", 500}, {"Camera C", 1}, {"Camera D", 0}};
    const BarLayout layout = layoutBars(QRect(0, 0, 600, 400), metrics, bars);
    CHECK_EQ(layout.bars.size(), 4);
    CHECK(layout.bars[0].width() > 100);
    CHECK(std::abs(layout.bars[1].width() * 2 - layout.bars[0].width()) <= 1);
    CHECK(layout.bars[2].width() >= 1);  // a value above zero always shows
    CHECK_EQ(layout.bars[3].width(), 0);
    CHECK_EQ(layout.bars[0].left(), layout.bars[1].left());  // the bars start on the same line
    CHECK(layout.bars[0].top() < layout.bars[1].top());      // in the order given
    CHECK(layout.height >= 4 * layout.rowHeight);

    // A very long name is cut, and the bars keep their room.
    const QVector<Bar> longName{{QString(300, 'x'), 10}, {"B", 5}};
    const BarLayout cut = layoutBars(QRect(0, 0, 600, 400), metrics, longName);
    CHECK(cut.labels[0].width() <= 600 * 35 / 100);
    CHECK(cut.bars[0].width() > 100);

    // No bar, or only zeros: nothing to divide by.
    CHECK(layoutBars(QRect(0, 0, 600, 400), metrics, {}).bars.isEmpty());
    CHECK_EQ(layoutBars(QRect(0, 0, 600, 400), metrics, {{"A", 0}}).bars[0].width(), 0);

    // The drawing really puts the bars where the layout says, in the colour of the palette.
    QImage image(600, 400, QImage::Format_ARGB32);
    QPalette palette;
    palette.setColor(QPalette::Base, Qt::white);
    palette.setColor(QPalette::Highlight, QColor(200, 30, 30));
    palette.setColor(QPalette::Text, Qt::black);
    {
        QPainter painter(&image);
        paintBars(painter, image.rect(), palette, bars);
    }
    CHECK(image.pixelColor(layout.bars[0].center()) == QColor(200, 30, 30));
    CHECK(image.pixelColor(layout.bars[1].center()) == QColor(200, 30, 30));
    CHECK(image.pixelColor(QPoint(layout.bars[1].right() + 2, layout.bars[1].center().y())) != QColor(200, 30, 30));
    CHECK(image.pixelColor(QPoint(599, 399)) == QColor(Qt::white));
    return TEST_RESULT();
}

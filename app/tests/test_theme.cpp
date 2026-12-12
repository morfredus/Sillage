// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The look: forcing dark or light changes the palette, "system" gives back the one the program started with, and an
// unknown code is "system". The title bar and the About window write the version: the build only for a pre-release.
#include <QApplication>
#include <QColor>
#include <QImage>
#include <QPainter>
#include <QPalette>
#include <QSettings>
#include <QStyle>
#include <QStyleOption>

#include "Theme.h"
#include "VersionText.h"
#include "check.h"

using namespace sillage::app;

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("sillage-test"));
    QCoreApplication::setApplicationName(QStringLiteral("test-theme"));
    QSettings().clear();
    const QColor start = QApplication::palette().color(QPalette::Window);

    CHECK_EQ(savedTheme().toStdString(), std::string("system"));
    applyTheme(QStringLiteral("dark"));
    CHECK_EQ(savedTheme().toStdString(), std::string("dark"));
    CHECK(QApplication::palette().color(QPalette::Window).lightness() < 100);
    CHECK(QApplication::palette().color(QPalette::Text).lightness() > 150);
    // Fusion draws the edge of a check box as the window colour made darker: invisible on a dark window. The dark theme draws
    // its own box, whose edge and mark must stand out from the window.
    {
        const QColor window = QApplication::palette().color(QPalette::Window);
        const auto indicator = [&](QStyle::State state) {
            QImage image(16, 16, QImage::Format_ARGB32);
            image.fill(window);
            QPainter painter(&image);
            QStyleOption option;
            option.rect = image.rect();
            option.palette = QApplication::palette();
            option.state = QStyle::State_Enabled | state;
            QApplication::style()->drawPrimitive(QStyle::PE_IndicatorCheckBox, &option, &painter);
            return image;
        };
        const auto brightest = [](const QImage& image, int x0, int x1, int y0, int y1) {
            int best = 0;
            for (int y = y0; y <= y1; ++y)
                for (int x = x0; x <= x1; ++x) best = std::max(best, image.pixelColor(x, y).lightness());
            return best;
        };
        const QImage empty = indicator(QStyle::State_Off), ticked = indicator(QStyle::State_On);
        CHECK(brightest(empty, 0, 3, 6, 9) > window.lightness() + 60);    // the left edge of an empty box
        CHECK(brightest(ticked, 3, 12, 3, 12) > window.lightness() + 100);  // the mark
        CHECK(ticked != empty);
    }
    applyTheme(QStringLiteral("light"));
    CHECK(QApplication::palette().color(QPalette::Window).lightness() > 200);
    CHECK(QApplication::palette().color(QPalette::Text).lightness() < 100);
    applyTheme(QStringLiteral("system"));
    CHECK(QApplication::palette().color(QPalette::Window) == start);
    applyTheme(QStringLiteral("nonsense"));
    CHECK_EQ(savedTheme().toStdString(), std::string("system"));

    // The title bar: the build only for a beta or a release candidate.
    CHECK_EQ(titleWithVersion(QStringLiteral("0.10.0"), QStringLiteral("1a2b3c4d")).toStdString(), std::string("Sillage 0.10.0"));
    CHECK_EQ(titleWithVersion(QStringLiteral("0.10.0-beta.5"), QStringLiteral("1a2b3c4d")).toStdString(),
             std::string("Sillage 0.10.0-beta.5 (build 1a2b3c4d)"));
    CHECK_EQ(titleWithVersion(QStringLiteral("1.0.0-rc.1"), QStringLiteral("unknown")).toStdString(), std::string("Sillage 1.0.0-rc.1 (build unknown)"));
    CHECK_EQ(titleWithVersion(QStringLiteral("0.10.0-beta.5"), QString()).toStdString(), std::string("Sillage 0.10.0-beta.5"));

    QSettings().clear();
    return TEST_RESULT();
}

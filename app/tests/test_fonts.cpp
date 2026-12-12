// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The font: applying a choice changes the whole program at once, the empty choice gives the system font back, and a saved
// choice is read again.
#include <QApplication>
#include <QFontDatabase>
#include <QSettings>

#include "Fonts.h"
#include "check.h"

using namespace sillage::app;

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("sillage-test"));
    QCoreApplication::setApplicationName(QStringLiteral("test-fonts"));
    QSettings().clear();
    const QFont start = systemFont();

    CHECK(savedFont() == FontChoice{});
    applyFont({QString(), 17});
    CHECK_EQ(QApplication::font().pointSize(), 17);
    CHECK_EQ(QApplication::font().family().toStdString(), start.family().toStdString());  // only the size changed

    const QString other = QFontDatabase::families().value(0);
    applyFont({other, 0});
    CHECK_EQ(QApplication::font().family().toStdString(), other.toStdString());
    CHECK_EQ(QApplication::font().pointSize(), start.pointSize());                        // the system size is kept

    applyFont({});
    CHECK_EQ(QApplication::font().family().toStdString(), start.family().toStdString());
    CHECK_EQ(QApplication::font().pointSize(), start.pointSize());

    saveFont({other, 14});
    CHECK(savedFont() == (FontChoice{other, 14}));
    saveFont({});
    CHECK(savedFont() == FontChoice{});

    QSettings().clear();
    return TEST_RESULT();
}

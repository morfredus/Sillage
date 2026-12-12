// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Qt's own texts (the file dialogs, Yes, No, Cancel...) come from the translation Qt ships, found next to the program,
// in the share folder of the packages or in the Qt install. Skipped (success) when this machine has none.
#include <QCoreApplication>
#include <QTranslator>
#include <iostream>

#include "Languages.h"
#include "check.h"

using namespace sillage::app;

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    CHECK(qtTranslationFile(QStringLiteral("xx")).isEmpty());  // no such language: nothing found, no failure

    const QString file = qtTranslationFile(QStringLiteral("fr"));
    if (file.isEmpty()) {
        std::cout << "SKIP: no Qt translation (qtbase_fr.qm) on this machine\n";
        return TEST_RESULT();
    }
    QTranslator qt;
    CHECK(qt.load(file));
    const QString source = QStringLiteral("Cancel");
    // The button of every dialog: in English until the translation is installed, in French after.
    CHECK_EQ(QCoreApplication::translate("QPlatformTheme", "Cancel").toStdString(), source.toStdString());
    QCoreApplication::installTranslator(&qt);
    const QString french = QCoreApplication::translate("QPlatformTheme", "Cancel");
    CHECK(!french.isEmpty() && french != source);
    QCoreApplication::removeTranslator(&qt);
    return TEST_RESULT();
}

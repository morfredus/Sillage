// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Qt's own texts (the file dialogs, Yes, No, Cancel...) come from the translation Qt ships, found next to the program,
// in the share folder of the packages or in the Qt install. Skipped (success) when this machine has none.
#include <QCoreApplication>
#include <QLocale>
#include <QTranslator>
#include <iostream>

#include "Languages.h"
#include "check.h"

using namespace sillage::app;

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("sillage-test"));
    QCoreApplication::setApplicationName(QStringLiteral("test-languages"));

    // Months and numbers follow the language of the program, whatever the system says.
    applyLocale(QStringLiteral("fr"));
    CHECK_EQ(QLocale().monthName(8, QLocale::ShortFormat).toStdString(), std::string("ao\u00fbt"));
    CHECK_EQ(QLocale().toString(3.25, 'f', 1).toStdString(), std::string("3,3"));
    CHECK(QLocale().toString(1240).size() > 4);  // a group separator (a narrow space in French)
    CHECK(applyLanguage(QStringLiteral("en")));  // English has no file to load: only the locale changes
    CHECK_EQ(QLocale().monthName(8, QLocale::ShortFormat).toStdString(), std::string("Aug"));
    CHECK_EQ(QLocale().toString(3.25, 'f', 1).toStdString(), std::string("3.3"));
    CHECK_EQ(QLocale().toString(1240).toStdString(), std::string("1,240"));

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

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <QString>
#include <QVector>

namespace sillage::app {

struct Language {
    QString code;        // "en", "fr"
    QString nativeName;  // "English", "Francais" as its own speakers write it
};

// English is the language of the source texts. Every other language is a translation file embedded in the
// program (`i18n/sillage_<code>.ts`), found here without any list to maintain.
QVector<Language> availableLanguages();

// The language saved by the person, else the system's, else English.
QString initialLanguage();

// The translation Qt ships for its own texts (the file dialogs, Yes, No, Cancel...) in `code`: next to the program (the
// Windows package), in the share folder of the Linux packages, else in the Qt install. Empty when there is none; those
// texts then stay in English.
QString qtTranslationFile(const QString& code);

// The months, the weekdays and the numbers follow the language of the program, not the one of the system: a person who
// chose English on a French system reads "Aug" and "1,240". Every default-built QLocale of the program reads this.
void applyLocale(const QString& code);

// Installs the translation for `code`, and the one of Qt's own texts when it can be found; English removes both. False
// when the code is unknown.
bool applyLanguage(const QString& code);

}  // namespace sillage::app

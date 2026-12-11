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

// Installs the translation for `code`; English removes it. False when the code is unknown.
bool applyLanguage(const QString& code);

}  // namespace sillage::app

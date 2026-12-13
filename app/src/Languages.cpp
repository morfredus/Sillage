// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "Languages.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QLibraryInfo>
#include <QLocale>
#include <QSettings>
#include <QTranslator>

namespace sillage::app {

namespace {

// Texts of Qt's own file dialog that its translation files lack (checked for French). Listed here so that the catalogs of
// the program carry them, whatever the language, and a translator fills them like any other text.
[[maybe_unused]] const char* const kQtGaps[] = {
    QT_TRANSLATE_NOOP("QFileDialog", "&Look in:"),
    QT_TRANSLATE_NOOP("QFileDialog", "Files of &type:"),
    QT_TRANSLATE_NOOP("QFileSystemModel", "File Folder"),
    QT_TRANSLATE_NOOP("QFileSystemModel", "Folder"),
    QT_TRANSLATE_NOOP("QFileSystemModel", "Drive"),
    QT_TRANSLATE_NOOP("QFileSystemModel", "File"),
    QT_TRANSLATE_NOOP("QFileSystemModel", "%1 File"),
};

constexpr auto kSource = "en";

QString qmPath(const QString& code) { return QStringLiteral(":/i18n/sillage_%1.qm").arg(code); }

// The translations currently installed, if any: the one of sillage and the one of Qt's own texts.
QTranslator*& installed() {
    static QTranslator* translator = nullptr;
    return translator;
}
QTranslator*& installedQt() {
    static QTranslator* translator = nullptr;
    return translator;
}

void remove(QTranslator*& translator) {
    if (!translator) return;
    QCoreApplication::removeTranslator(translator);
    delete translator;
    translator = nullptr;
}

}  // namespace

QVector<Language> availableLanguages() {
    QVector<Language> out{{kSource, QStringLiteral("English")}};
    const QStringList files = QDir(QStringLiteral(":/i18n")).entryList({QStringLiteral("sillage_*.qm")}, QDir::Files, QDir::Name);
    for (const QString& file : files) {
        const QString code = file.mid(QStringLiteral("sillage_").size(), file.size() - QStringLiteral("sillage_.qm").size());
        QTranslator t;
        if (!t.load(qmPath(code))) continue;
        // Each language writes its own name: it is a translated text like any other.
        const QString name = t.translate("Languages", "English");
        out.append({code, name.isEmpty() ? code : name});
    }
    return out;
}

QString initialLanguage() {
    const QString saved = QSettings().value(QStringLiteral("language")).toString();
    const QVector<Language> languages = availableLanguages();
    const auto known = [&](const QString& code) {
        for (const Language& l : languages)
            if (l.code == code) return true;
        return false;
    };
    if (known(saved)) return saved;
    const QString system = QLocale::system().name().section('_', 0, 0);
    return known(system) ? system : QString::fromLatin1(kSource);
}

QString qtTranslationFile(const QString& code) {
    // qtbase_<code>.qm in the Qt install and the Linux packages; windeployqt writes the same texts as qt_<code>.qm.
    const QString exe = QCoreApplication::applicationDirPath();
    for (const QString& dir : {exe + QStringLiteral("/translations"), exe + QStringLiteral("/../share/sillage/translations"),
                               QLibraryInfo::path(QLibraryInfo::TranslationsPath)}) {
        for (const char* pattern : {"qtbase_%1.qm", "qt_%1.qm"}) {
            const QString file = QDir::cleanPath(dir + QLatin1Char('/') + QString::fromLatin1(pattern).arg(code));
            if (QFileInfo::exists(file)) return file;
        }
    }
    return {};
}

void applyLocale(const QString& code) { QLocale::setDefault(QLocale(code)); }

bool applyLanguage(const QString& code) {
    // The locale first: the windows retranslate while the translators are installed, and format their months and numbers then.
    const QLocale previous;
    applyLocale(code);
    remove(installed());
    remove(installedQt());
    if (code != QLatin1String(kSource)) {
        auto* t = new QTranslator;
        if (!t->load(qmPath(code))) {
            delete t;
            QLocale::setDefault(previous);
            return false;
        }
        QCoreApplication::installTranslator(t);
        installed() = t;
        // Qt's own texts: a missing file is no failure, they simply stay in English.
        auto* qt = new QTranslator;
        if (qt->load(qtTranslationFile(code))) {
            QCoreApplication::installTranslator(qt);
            installedQt() = qt;
        } else {
            delete qt;
        }
    }
    QSettings().setValue(QStringLiteral("language"), code);
    return true;
}

}  // namespace sillage::app

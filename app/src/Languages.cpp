// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "Languages.h"

#include <QCoreApplication>
#include <QDir>
#include <QLocale>
#include <QSettings>
#include <QTranslator>

namespace sillage::app {

namespace {

constexpr auto kSource = "en";

QString qmPath(const QString& code) { return QStringLiteral(":/i18n/sillage_%1.qm").arg(code); }

// The translation currently installed, if any.
QTranslator*& installed() {
    static QTranslator* translator = nullptr;
    return translator;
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

bool applyLanguage(const QString& code) {
    if (installed()) {
        QCoreApplication::removeTranslator(installed());
        delete installed();
        installed() = nullptr;
    }
    if (code != QLatin1String(kSource)) {
        auto* t = new QTranslator;
        if (!t->load(qmPath(code))) {
            delete t;
            return false;
        }
        QCoreApplication::installTranslator(t);
        installed() = t;
    }
    QSettings().setValue(QStringLiteral("language"), code);
    return true;
}

}  // namespace sillage::app

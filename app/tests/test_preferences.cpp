// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The right-click entry in the settings is a plain box: ticked and OK writes it, unticked and OK removes it, and
// leaving the box alone touches nothing. Windows works on a throwaway registry key, Linux on a throwaway home.
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QTabWidget>
#include <QTemporaryDir>

#include "ContextRulesEditor.h"
#include "Fonts.h"
#include "IndexDialog.h"
#include "LibraryBases.h"
#include "PreferencesDialog.h"
#include "ShellIntegration.h"
#include "check.h"

using namespace sillage::app;

namespace {
QCheckBox* autoIndexBox(PreferencesDialog& dialog) {
    for (QCheckBox* box : dialog.findChildren<QCheckBox*>()) {
        if (box->text().contains(QStringLiteral("index when the program starts"))) return box;
    }
    return nullptr;
}

QCheckBox* shellBox(PreferencesDialog& dialog) {
    for (QCheckBox* box : dialog.findChildren<QCheckBox*>()) {
        if (box->text().contains(QStringLiteral("right-click"))) return box;
    }
    return nullptr;
}
}  // namespace

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("sillage-test"));
    QCoreApplication::setApplicationName(QStringLiteral("test-preferences"));
    QSettings().clear();

    ShellPlaces places;
    QTemporaryDir home;
#ifdef Q_OS_WIN
    const QString root = QStringLiteral("HKEY_CURRENT_USER\\Software\\sillage-test-prefs");
    places.registryRoot = root + QStringLiteral("\\Classes");
#else
    places.home = home.path();
#endif

    // The index is updated at start-up only when asked: off by default, and the box in the settings writes the choice.
    CHECK(!autoIndexUpdate());
    {
        PreferencesDialog dialog(nullptr, places);
        QCheckBox* box = autoIndexBox(dialog);
        CHECK(box && !box->isChecked());
        box->setChecked(true);
        static_cast<QDialog&>(dialog).accept();
    }
    CHECK(autoIndexUpdate());
    {
        PreferencesDialog dialog(nullptr, places);
        QCheckBox* box = autoIndexBox(dialog);
        CHECK(box && box->isChecked());  // the box shows what was saved
        box->setChecked(false);
        static_cast<QDialog&>(dialog).accept();
    }
    CHECK(!autoIndexUpdate());

    // When two sidecars disagree, the most recently written one wins unless the person names a main cataloguer.
    CHECK(preferredSidecar().isEmpty());
    const auto preferBox = [](PreferencesDialog& dialog) {
        for (QComboBox* c : dialog.findChildren<QComboBox*>())
            if (c->findData(QStringLiteral("dxo")) >= 0) return c;
        return static_cast<QComboBox*>(nullptr);
    };
    {
        PreferencesDialog dialog(nullptr, places);
        QComboBox* box = preferBox(dialog);
        CHECK(box && box->currentData().toString().isEmpty());
        box->setCurrentIndex(box->findData(QStringLiteral("dxo")));
        static_cast<QDialog&>(dialog).accept();
    }
    CHECK(preferredSidecar() == QStringLiteral("dxo"));
    CHECK(savedIndexRequest(QStringLiteral("c.db")).preferredSidecar == QStringLiteral("dxo"));
    {
        PreferencesDialog dialog(nullptr, places);
        QComboBox* box = preferBox(dialog);
        CHECK(box && box->currentData().toString() == QStringLiteral("dxo"));      // the box shows what was saved
        box->setCurrentIndex(0);
        static_cast<QDialog&>(dialog).accept();
    }
    CHECK(preferredSidecar().isEmpty());
    setPreferredSidecar(QStringLiteral("not a reader"));      // a value that is not a reader is forgotten
    CHECK(preferredSidecar().isEmpty());

    // digiKam's library: found from digiKam's own configuration (a SQLite base only), never read unless asked, and a reader one can trust.
    {
        QTemporaryDir dk;
        QFile base(dk.filePath(QStringLiteral("digikam4.db")));
        CHECK(base.open(QIODevice::WriteOnly));
        base.write("x");
        base.close();
        const auto writeRc = [&](const QString& name, const QString& type) {
            QFile rc(dk.filePath(name));
            CHECK(rc.open(QIODevice::WriteOnly | QIODevice::Text));
            rc.write(("[Other]\nKey=1\n\n[Database Settings]\nDatabase Type=" + type + "\nDatabase Name=" + dk.path() + "/\n").toUtf8());
            return dk.filePath(name);
        };
        const QString baseFile = QDir::cleanPath(dk.filePath(QStringLiteral("digikam4.db")));
        CHECK_EQ(detectedBase(QStringLiteral("digikam"), {writeRc(QStringLiteral("rc-sqlite"), QStringLiteral("QSQLITE"))}).toStdString(), baseFile.toStdString());
        CHECK(detectedBase(QStringLiteral("digikam"), {writeRc(QStringLiteral("rc-mysql"), QStringLiteral("QMYSQL"))}).isEmpty());   // a server, not a file
        CHECK(detectedBase(QStringLiteral("digikam"), {dk.filePath(QStringLiteral("no-such-rc"))}).isEmpty());

        CHECK(savedBase(QStringLiteral("digikam")).isEmpty());                                  // off until the person ticks the box
        QSettings().setValue(QStringLiteral("digikamOn"), true);
        QSettings().setValue(QStringLiteral("digikamBase"), baseFile);
        CHECK_EQ(savedBase(QStringLiteral("digikam")).toStdString(), baseFile.toStdString());
        CHECK_EQ(savedIndexRequest(QStringLiteral("c.db")).digikamBase.toStdString(), baseFile.toStdString());
        QSettings().setValue(QStringLiteral("digikamBase"), dk.filePath(QStringLiteral("gone.db")));
        CHECK(savedBase(QStringLiteral("digikam")).isEmpty());                                  // the file is gone: nothing is asked of the engine
        QSettings().remove(QStringLiteral("digikamOn"));
        QSettings().remove(QStringLiteral("digikamBase"));

        setPreferredSidecar(QStringLiteral("digikam"));                       // digiKam can be the one to trust
        CHECK(preferredSidecar() == QStringLiteral("digikam"));
        setPreferredSidecar(QString());
    }

    // The sources of the library are chosen here too, with the same settings as the indexing window: the sidecar readers ticked
    // and digiKam's library.
    {
        QSettings().remove(QStringLiteral("indexProviders"));
        const auto boxNamed = [](PreferencesDialog& dialog, const QString& text) {
            for (QCheckBox* b : dialog.findChildren<QCheckBox*>())
                if (b->text() == text) return b;
            return static_cast<QCheckBox*>(nullptr);
        };
        QTemporaryDir dk;
        QFile base(dk.filePath(QStringLiteral("digikam4.db")));
        CHECK(base.open(QIODevice::WriteOnly));
        base.write("x");
        base.close();
        {
            PreferencesDialog dialog(nullptr, places);
            QCheckBox* darktable = boxNamed(dialog, QStringLiteral("darktable"));
            QCheckBox* dxo = boxNamed(dialog, QStringLiteral("DxO PhotoLab"));
            QCheckBox* digikam = boxNamed(dialog, QStringLiteral("Also read the library of digiKam (read only)"));
            CHECK(darktable && darktable->isChecked() && dxo && dxo->isChecked());     // all of them the first time
            CHECK(digikam && !digikam->isChecked());                                   // digiKam is never read unless asked
            if (dxo) dxo->setChecked(false);
            QLineEdit* path = dialog.findChild<QLineEdit*>(QStringLiteral("digikamBase"));
            CHECK(path != nullptr);
            if (path) path->setText(dk.filePath(QStringLiteral("digikam4.db")));
            if (digikam) digikam->setChecked(true);
            static_cast<QDialog&>(dialog).accept();
        }
        CHECK(!savedProviders().contains(QStringLiteral("dxo")) && savedProviders().contains(QStringLiteral("darktable")));
        CHECK(baseEnabled(QStringLiteral("digikam")));
        CHECK_EQ(rootLines(QStringLiteral(" /Photos=/mnt/p \nnonsense\n\n=x\n/A=B")).size(), 2);
        saveBaseRootsText(QStringLiteral("digikam"), QStringLiteral("/Photos=/mnt/p"));
        CHECK_EQ(savedIndexRequest(QStringLiteral("c.db")).digikamRoots.size(), 1);
        saveBaseRootsText(QStringLiteral("digikam"), QString());
        CHECK_EQ(savedBase(QStringLiteral("digikam")).toStdString(), QDir::cleanPath(dk.filePath(QStringLiteral("digikam4.db"))).toStdString());
        QSettings().remove(QStringLiteral("digikamOn"));
        QSettings().remove(QStringLiteral("digikamBase"));
        QSettings().remove(QStringLiteral("indexProviders"));
    }

    // darktable and Lightroom Classic, handled as digiKam is: found where they keep their base, never read unless asked.
    {
        QTemporaryDir folder;
        const auto touch = [&](const QString& name) {
            QFile f(folder.filePath(name));
            CHECK(f.open(QIODevice::WriteOnly));
            f.write("x");
            return QDir::cleanPath(f.fileName());
        };
        CHECK(detectedBase(QStringLiteral("darktable"), {folder.path()}).isEmpty());
        CHECK(detectedBase(QStringLiteral("lightroom"), {folder.path()}).isEmpty());
        const QString library = touch(QStringLiteral("library.db"));
        const QString catalog = touch(QStringLiteral("Catalogue.lrcat"));
        CHECK_EQ(detectedBase(QStringLiteral("darktable"), {folder.path()}).toStdString(), library.toStdString());
        CHECK_EQ(detectedBase(QStringLiteral("lightroom"), {folder.path()}).toStdString(), catalog.toStdString());

        for (const QString& key : {QStringLiteral("darktable"), QStringLiteral("lightroom")}) {
            const QString file = key == QLatin1String("darktable") ? library : catalog;
            QSettings().setValue(key + QStringLiteral("Base"), file);
            CHECK(savedBase(key).isEmpty());                        // off until the person ticks the box
            QSettings().setValue(key + QStringLiteral("On"), true);
            CHECK_EQ(savedBase(key).toStdString(), file.toStdString());
            saveBaseRootsText(key, QStringLiteral("/old=/new\nnonsense"));
        }
        const IndexRequest request = savedIndexRequest(QStringLiteral("c.db"));
        CHECK_EQ(request.darktableBase.toStdString(), library.toStdString());
        CHECK_EQ(request.lightroomBase.toStdString(), catalog.toStdString());
        CHECK(request.darktableRoots.size() == 1 && request.lightroomRoots.size() == 1 && request.digikamBase.isEmpty());
        for (const QString& key : {QStringLiteral("darktable"), QStringLiteral("lightroom")})
            for (const char* suffix : {"On", "Base", "Roots"}) QSettings().remove(key + QLatin1String(suffix));
        for (const QString& id : {QStringLiteral("darktable-db"), QStringLiteral("lightroom")}) {
            setPreferredSidecar(id);
            CHECK(preferredSidecar() == id);
        }
        setPreferredSidecar(QString());
    }

    CHECK(!shellIntegrationInstalled(places));
    {
        PreferencesDialog dialog(nullptr, places);
        dialog.show();
        QCheckBox* box = shellBox(dialog);
        CHECK(box != nullptr);
        CHECK(box && !box->isChecked());
        static_cast<QDialog&>(dialog).accept();                      // left alone: nothing written
        CHECK(!shellIntegrationInstalled(places));
    }
    {
        PreferencesDialog dialog(nullptr, places);
        dialog.show();
        QCheckBox* box = shellBox(dialog);
        CHECK(box != nullptr);
        if (box) box->setChecked(true);
        static_cast<QDialog&>(dialog).accept();
        CHECK(shellIntegrationInstalled(places));
    }
    {
        PreferencesDialog dialog(nullptr, places);
        dialog.show();
        QCheckBox* box = shellBox(dialog);
        CHECK(box && box->isChecked());        // the box shows what is installed
        if (box) box->setChecked(false);
        static_cast<QDialog&>(dialog).accept();
        CHECK(!shellIntegrationInstalled(places));
    }
    {
        PreferencesDialog dialog(nullptr, places);
        dialog.show();
        QCheckBox* box = shellBox(dialog);
        if (box) box->setChecked(true);
        dialog.reject();                       // cancelled: nothing written
        CHECK(!shellIntegrationInstalled(places));
    }
    // The font is previewed on the whole program while it is picked, given back on Cancel and kept on OK.
    {
        const int start = QApplication::font().pointSize();
        {
            PreferencesDialog dialog(nullptr, places);
            dialog.show();
            QSpinBox* size = dialog.findChild<QSpinBox*>();
            CHECK(size != nullptr);
            if (size) size->setValue(start + 5);
            CHECK_EQ(QApplication::font().pointSize(), start + 5);   // previewed at once
            dialog.reject();
            CHECK_EQ(QApplication::font().pointSize(), start);       // cancelled: given back
            CHECK(savedFont() == FontChoice{});
        }
        {
            PreferencesDialog dialog(nullptr, places);
            dialog.show();
            QSpinBox* size = dialog.findChild<QSpinBox*>();
            if (size) size->setValue(start + 5);
            static_cast<QDialog&>(dialog).accept();
            CHECK_EQ(savedFont().pointSize, start + 5);
            CHECK_EQ(QApplication::font().pointSize(), start + 5);
        }
        applyFont({});
        saveFont({});
    }
#ifdef Q_OS_WIN
    QSettings("HKEY_CURRENT_USER\\Software", QSettings::NativeFormat).remove(QStringLiteral("sillage-test-prefs"));
#endif
    QSettings().clear();

    // The settings are tabs by theme, in a fixed order; the contexts tab can be opened on its own.
    {
        PreferencesDialog dialog(nullptr, places);
        dialog.show();
        auto* tabs = dialog.findChild<QTabWidget*>();
        CHECK(tabs != nullptr);
        if (tabs) {
            CHECK_EQ(tabs->count(), 5);
            CHECK(tabs->tabText(0) == QStringLiteral("Language and appearance") && tabs->tabText(1) == QStringLiteral("Indexing"));
            CHECK(tabs->tabText(2) == QStringLiteral("Contexts"));
            CHECK(tabs->tabText(3) == QStringLiteral("Updates") && tabs->tabText(4) == QStringLiteral("File manager"));
            CHECK_EQ(tabs->currentIndex(), 0);
            dialog.showContexts();
            CHECK_EQ(tabs->currentIndex(), 2);
        }
    }

    // The keyword rules are edited in their tab: nothing is kept on Cancel or when left alone, and OK keeps what was changed.
    {
        QSettings().remove(QStringLiteral("contexts/rules"));
        sillage::Photo p;
        p.keywords = sillage::Value<std::vector<std::string>>::known({"Voyage"});
        sillage::DatasetBuilder builder;
        builder.add(p);
        sillage::Engine engine;
        engine.load(builder.build());
        {
            PreferencesDialog dialog(nullptr, places, &engine);
            static_cast<QDialog&>(dialog).accept();                       // left alone
            CHECK(!dialog.contextRulesChanged() && savedContextRules().rules.empty());
        }
        {
            PreferencesDialog dialog(nullptr, places, &engine);
            dialog.show();
            for (QPushButton* b : dialog.findChildren<QPushButton*>())
                if (b->text() == QStringLiteral("Add")) b->click();
            dialog.reject();                                             // cancelled
            CHECK(!dialog.contextRulesChanged() && savedContextRules().rules.empty());
        }
        {
            PreferencesDialog dialog(nullptr, places, &engine);
            dialog.show();
            for (QPushButton* b : dialog.findChildren<QPushButton*>())
                if (b->text() == QStringLiteral("Add")) b->click();
            static_cast<QDialog&>(dialog).accept();
            CHECK(dialog.contextRulesChanged());
            CHECK(dialog.contextRules().rules.size() == 1 && savedContextRules().rules.size() == 1);
        }
        QSettings().remove(QStringLiteral("contexts/rules"));
    }
    return TEST_RESULT();
}

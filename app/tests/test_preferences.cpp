// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The right-click entry in the settings is a plain box: ticked and OK writes it, unticked and OK removes it, and
// leaving the box alone touches nothing. Windows works on a throwaway registry key, Linux on a throwaway home.
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QTabWidget>
#include <QTemporaryDir>

#include "ContextRulesEditor.h"
#include "Fonts.h"
#include "IndexDialog.h"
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
            CHECK_EQ(tabs->count(), 6);
            CHECK(tabs->tabText(0) == QStringLiteral("Language and appearance") && tabs->tabText(1) == QStringLiteral("Indexing"));
            CHECK(tabs->tabText(2) == QStringLiteral("Sidecars") && tabs->tabText(3) == QStringLiteral("Contexts"));
            CHECK(tabs->tabText(4) == QStringLiteral("Updates") && tabs->tabText(5) == QStringLiteral("File manager"));
            CHECK_EQ(tabs->currentIndex(), 0);
            dialog.showContexts();
            CHECK_EQ(tabs->currentIndex(), 3);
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

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The right-click entry in the settings is a plain box: ticked and OK writes it, unticked and OK removes it, and
// leaving the box alone touches nothing. Windows works on a throwaway registry key, Linux on a throwaway home.
#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QSettings>
#include <QSpinBox>
#include <QTemporaryDir>

#include "Fonts.h"
#include "PreferencesDialog.h"
#include "ShellIntegration.h"
#include "check.h"

using namespace sillage::app;

namespace {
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
    return TEST_RESULT();
}

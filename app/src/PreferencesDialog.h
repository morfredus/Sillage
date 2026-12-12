// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The settings: language, where new catalogs go, the new-version check, and the entry in the file manager's menu.
// Every choice is a plain control applied with OK, the right-click entry included: ticked = present, unticked = removed.
#pragma once

#include <QDialog>

#include "ShellIntegration.h"

class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPushButton;

namespace sillage::app {

class PreferencesDialog : public QDialog {
    Q_OBJECT
public:
    // `places`: where the file manager entry is written (a test points it elsewhere).
    explicit PreferencesDialog(QWidget* parent = nullptr, const ShellPlaces& places = {});

signals:
    // "Check now" was pressed: the window that owns the check runs it.
    void checkNowRequested();

protected:
    void changeEvent(QEvent* event) override;
    void accept() override;

private:
    void retranslate();
    void chooseDirectory();
    void applyShellChoice();

    ShellPlaces places_;
    QGroupBox* languageBox_ = nullptr;
    QComboBox* language_ = nullptr;
    QGroupBox* appearanceBox_ = nullptr;
    QComboBox* theme_ = nullptr;
    QGroupBox* catalogBox_ = nullptr;
    QLabel* catalogNote_ = nullptr;
    QLineEdit* directory_ = nullptr;
    QPushButton* browse_ = nullptr;
    QPushButton* reset_ = nullptr;
    QGroupBox* updatesBox_ = nullptr;
    QCheckBox* check_ = nullptr;
    QCheckBox* prereleases_ = nullptr;
    QPushButton* checkNow_ = nullptr;
    QGroupBox* shellBox_ = nullptr;
    QCheckBox* shell_ = nullptr;
    QPushButton* ok_ = nullptr;
    QPushButton* cancel_ = nullptr;
};

}  // namespace sillage::app

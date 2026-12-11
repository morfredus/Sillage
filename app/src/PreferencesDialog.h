// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The settings: language, where new catalogs go, the new-version check, and the entry in the file manager's menu.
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
    void refreshShell();
    void installShell();
    void removeShell();

    ShellPlaces places_;
    QGroupBox* languageBox_ = nullptr;
    QComboBox* language_ = nullptr;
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
    QLabel* shellState_ = nullptr;
    QPushButton* install_ = nullptr;
    QPushButton* remove_ = nullptr;
    QPushButton* ok_ = nullptr;
    QPushButton* cancel_ = nullptr;
};

}  // namespace sillage::app

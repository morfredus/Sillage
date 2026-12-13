// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The settings: language, appearance, font, where new catalogs go, the new-version check, and the entry in the file manager's menu.
// Every choice is a plain control applied with OK, the right-click entry included: ticked = present, unticked = removed.
#pragma once

#include <QDialog>

#include "Fonts.h"
#include "ShellIntegration.h"

class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;

namespace sillage::app {

class PreferencesDialog : public QDialog {
    Q_OBJECT
public:
    // `places`: where the file manager entry is written (a test points it elsewhere).
    explicit PreferencesDialog(QWidget* parent = nullptr, const ShellPlaces& places = {});

    // Cancel (or closing the window) gives the font that was there before back.
    void reject() override;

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
    FontChoice fontChoice() const;
    void previewFont();
    void resetFont();

    ShellPlaces places_;
    QGroupBox* languageBox_ = nullptr;
    QComboBox* language_ = nullptr;
    QGroupBox* appearanceBox_ = nullptr;
    QComboBox* theme_ = nullptr;
    QGroupBox* fontBox_ = nullptr;
    QComboBox* fontFamily_ = nullptr;
    QSpinBox* fontSize_ = nullptr;
    QLabel* fontFamilyLabel_ = nullptr;
    QLabel* fontSizeLabel_ = nullptr;
    QPushButton* fontReset_ = nullptr;
    FontChoice fontAtOpening_;
    QGroupBox* catalogBox_ = nullptr;
    QLabel* catalogNote_ = nullptr;
    QLineEdit* directory_ = nullptr;
    QPushButton* browse_ = nullptr;
    QPushButton* reset_ = nullptr;
    QGroupBox* updatesBox_ = nullptr;
    QGroupBox* indexBox_ = nullptr;
    QCheckBox* autoIndex_ = nullptr;
    QLabel* preferLabel_ = nullptr;
    QComboBox* prefer_ = nullptr;
    QCheckBox* check_ = nullptr;
    QCheckBox* prereleases_ = nullptr;
    QPushButton* checkNow_ = nullptr;
    QGroupBox* shellBox_ = nullptr;
    QCheckBox* shell_ = nullptr;
    QPushButton* ok_ = nullptr;
    QPushButton* cancel_ = nullptr;
};

}  // namespace sillage::app

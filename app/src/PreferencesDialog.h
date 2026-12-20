// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The settings, in tabs by theme: language and appearance, indexing (where catalogs go, which sources feed the library and which
// one counts), contexts (the keyword rules), updates, and the entry in the file manager's menu. Every choice is a plain control applied with OK, the right-click
// entry included: ticked = present, unticked = removed.
#pragma once

#include <QDialog>

#include "ContextRulesEditor.h"
#include "Fonts.h"
#include "ShellIntegration.h"

class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTabWidget;

namespace sillage::app {

class PreferencesDialog : public QDialog {
    Q_OBJECT
public:
    // `places`: where the file manager entry is written (a test points it elsewhere). `engine`: the one that holds the open
    // catalog, whose keywords the contexts tab offers (none: the rules can still be edited, only no keyword is listed); the
    // rules start as that engine holds them, or as the settings keep them.
    explicit PreferencesDialog(QWidget* parent = nullptr, const ShellPlaces& places = {}, const Engine* engine = nullptr);

    // The window opens on the contexts tab (the menu entry "Contexts from keywords").
    void showContexts();
    // The rules as they stand, and whether OK changed them: the window that owns the engine hands them over when it did.
    ContextRules contextRules() const { return contexts_->rules(); }
    bool contextRulesChanged() const { return changedRules_; }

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
    void chooseExiftool();
    void refreshExiftool();
    void chooseDigikam();
    void refreshDigikam();
    QStringList sidecarChoice() const;
    void applyShellChoice();
    FontChoice fontChoice() const;
    void previewFont();
    void resetFont();

    ShellPlaces places_;
    QTabWidget* tabs_ = nullptr;
    QWidget* contextsPage_ = nullptr;
    ContextRulesEditor* contexts_ = nullptr;
    std::string rulesAtOpening_;
    bool changedRules_ = false;
    QGroupBox* sidecarsBox_ = nullptr;
    QGroupBox* csvBox_ = nullptr;
    QLabel* csvLabel_ = nullptr;
    QComboBox* csv_ = nullptr;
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
    QGroupBox* exiftoolBox_ = nullptr;
    QLabel* exiftoolNote_ = nullptr;
    QLineEdit* exiftool_ = nullptr;
    QPushButton* exiftoolButton_ = nullptr;
    QLabel* exiftoolState_ = nullptr;
    int exiftoolCheck_ = 0;
    QLabel* preferLabel_ = nullptr;
    QComboBox* prefer_ = nullptr;
    QLabel* sidecarsLabel_ = nullptr;
    QCheckBox* darktable_ = nullptr;
    QCheckBox* xmp_ = nullptr;
    QCheckBox* dxo_ = nullptr;
    QCheckBox* lightcraft_ = nullptr;
    QCheckBox* rawtherapee_ = nullptr;
    QCheckBox* art_ = nullptr;
    QCheckBox* digikam_ = nullptr;
    QLineEdit* digikamBase_ = nullptr;
    QPushButton* digikamButton_ = nullptr;
    QLabel* digikamState_ = nullptr;
    QPlainTextEdit* digikamRoots_ = nullptr;
    QCheckBox* check_ = nullptr;
    QCheckBox* prereleases_ = nullptr;
    QPushButton* checkNow_ = nullptr;
    QGroupBox* shellBox_ = nullptr;
    QCheckBox* shell_ = nullptr;
    QPushButton* ok_ = nullptr;
    QPushButton* cancel_ = nullptr;
};

}  // namespace sillage::app

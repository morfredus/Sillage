// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "PreferencesDialog.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QEvent>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include "CatalogLocation.h"
#include "Languages.h"
#include "UpdateChecker.h"

namespace sillage::app {

PreferencesDialog::PreferencesDialog(QWidget* parent, const ShellPlaces& places) : QDialog(parent), places_(places) {
    languageBox_ = new QGroupBox;
    language_ = new QComboBox;
    const QString current = initialLanguage();
    for (const Language& l : availableLanguages()) {
        language_->addItem(l.nativeName, l.code);
        if (l.code == current) language_->setCurrentIndex(language_->count() - 1);
    }
    auto* languageLayout = new QVBoxLayout(languageBox_);
    languageLayout->addWidget(language_);

    catalogBox_ = new QGroupBox;
    catalogNote_ = new QLabel;
    catalogNote_->setWordWrap(true);
    directory_ = new QLineEdit(QDir::toNativeSeparators(catalogDirectory()));
    directory_->setReadOnly(true);
    browse_ = new QPushButton;
    reset_ = new QPushButton;
    auto* row = new QHBoxLayout;
    row->addWidget(directory_, 1);
    row->addWidget(browse_);
    row->addWidget(reset_);
    auto* catalogLayout = new QVBoxLayout(catalogBox_);
    catalogLayout->addWidget(catalogNote_);
    catalogLayout->addLayout(row);

    updatesBox_ = new QGroupBox;
    const UpdateSettings updates = updateSettings();
    check_ = new QCheckBox;
    check_->setChecked(updates.check);
    prereleases_ = new QCheckBox;
    prereleases_->setChecked(updates.prereleases);
    prereleases_->setEnabled(updates.check);
    checkNow_ = new QPushButton;
    auto* updatesLayout = new QVBoxLayout(updatesBox_);
    updatesLayout->addWidget(check_);
    updatesLayout->addWidget(prereleases_);
    updatesLayout->addWidget(checkNow_, 0, Qt::AlignLeft);

    shellBox_ = new QGroupBox;
    shellState_ = new QLabel;
    shellState_->setWordWrap(true);
    install_ = new QPushButton;
    remove_ = new QPushButton;
    auto* shellButtons = new QHBoxLayout;
    shellButtons->addWidget(install_);
    shellButtons->addWidget(remove_);
    shellButtons->addStretch(1);
    auto* shellLayout = new QVBoxLayout(shellBox_);
    shellLayout->addWidget(shellState_);
    shellLayout->addLayout(shellButtons);
    shellBox_->setVisible(shellIntegrationSupported());

    ok_ = new QPushButton;
    ok_->setDefault(true);
    cancel_ = new QPushButton;
    auto* buttons = new QHBoxLayout;
    buttons->addStretch(1);
    buttons->addWidget(ok_);
    buttons->addWidget(cancel_);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(languageBox_);
    layout->addWidget(catalogBox_);
    layout->addWidget(updatesBox_);
    layout->addWidget(shellBox_);
    layout->addLayout(buttons);
    resize(620, 0);

    connect(browse_, &QPushButton::clicked, this, &PreferencesDialog::chooseDirectory);
    connect(reset_, &QPushButton::clicked, this, [this] { directory_->setText(QDir::toNativeSeparators(defaultCatalogDirectory())); });
    connect(check_, &QCheckBox::toggled, prereleases_, &QWidget::setEnabled);
    connect(checkNow_, &QPushButton::clicked, this, &PreferencesDialog::checkNowRequested);
    connect(install_, &QPushButton::clicked, this, &PreferencesDialog::installShell);
    connect(remove_, &QPushButton::clicked, this, &PreferencesDialog::removeShell);
    connect(ok_, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancel_, &QPushButton::clicked, this, &QDialog::reject);
    retranslate();
}

void PreferencesDialog::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && ok_) retranslate();
    QDialog::changeEvent(event);
}

void PreferencesDialog::retranslate() {
    setWindowTitle(tr("Settings"));
    languageBox_->setTitle(tr("Language"));
    catalogBox_->setTitle(tr("Catalogs"));
    catalogNote_->setText(tr("The folder where a new catalog is proposed. By default, a \"catalog\" folder next to the program when it can be "
                             "written, otherwise the personal data folder."));
    browse_->setText(tr("Choose..."));
    reset_->setText(tr("Default"));
    updatesBox_->setTitle(tr("New versions"));
    check_->setText(tr("Look for a new version once a day (asks GitHub; nothing else is sent)"));
    prereleases_->setText(tr("Also tell me about beta and release candidates (otherwise final versions only)"));
    checkNow_->setText(tr("Check now"));
    shellBox_->setTitle(tr("File manager"));
    install_->setText(tr("Add \"Add to sillage\" to the right-click menu"));
    remove_->setText(tr("Remove it"));
    ok_->setText(tr("OK"));
    cancel_->setText(tr("Cancel"));
    refreshShell();
}

void PreferencesDialog::chooseDirectory() {
    const QString dir = QFileDialog::getExistingDirectory(this, tr("Catalogs folder"), directory_->text());
    if (!dir.isEmpty()) directory_->setText(QDir::toNativeSeparators(dir));
}

void PreferencesDialog::refreshShell() {
    const bool installed = shellIntegrationInstalled(places_);
    shellState_->setText(installed ? tr("The right-click menu of a folder offers \"Add to sillage\".")
                                   : tr("A right-click on a folder can offer \"Add to sillage\": it opens the indexing window with that folder."));
    install_->setEnabled(!installed);
    remove_->setEnabled(installed);
}

void PreferencesDialog::installShell() {
    QString error;
    // The entry is written in the language of the window at this moment.
    const QString label = tr("Add to sillage");
    if (!installShellIntegration(QCoreApplication::applicationFilePath(), label, places_, &error)) {
        QMessageBox::warning(this, windowTitle(), tr("The menu entry could not be written: %1").arg(error));
    }
    refreshShell();
}

void PreferencesDialog::removeShell() {
    QString error;
    if (!removeShellIntegration(places_, &error)) {
        QMessageBox::warning(this, windowTitle(), tr("The menu entry could not be removed: %1").arg(error));
    }
    refreshShell();
}

void PreferencesDialog::accept() {
    const QString code = language_->currentData().toString();
    if (code != initialLanguage()) applyLanguage(code);
    // The default folder is stored as "no choice", so a program moved elsewhere follows its own folder.
    const QString chosen = QDir::cleanPath(QDir::fromNativeSeparators(directory_->text()));
    setCatalogDirectory(chosen == QDir::cleanPath(defaultCatalogDirectory()) ? QString() : chosen);
    UpdateSettings updates = updateSettings();
    updates.check = check_->isChecked();
    updates.prereleases = prereleases_->isChecked();
    saveUpdateSettings(updates);
    QDialog::accept();
}

}  // namespace sillage::app

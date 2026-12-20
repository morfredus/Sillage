// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "PreferencesDialog.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QEvent>
#include <algorithm>
#include <QFileDialog>
#include <QFontDatabase>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTabWidget>
#include <QVBoxLayout>

#include "CatalogLocation.h"
#include "CsvTable.h"
#include "IndexDialog.h"
#include "Languages.h"
#include "Theme.h"
#include "UpdateChecker.h"

namespace sillage::app {

PreferencesDialog::PreferencesDialog(QWidget* parent, const ShellPlaces& places, const Engine* engine) : QDialog(parent), places_(places) {
    languageBox_ = new QGroupBox;
    language_ = new QComboBox;
    const QString current = initialLanguage();
    for (const Language& l : availableLanguages()) {
        language_->addItem(l.nativeName, l.code);
        if (l.code == current) language_->setCurrentIndex(language_->count() - 1);
    }
    auto* languageLayout = new QVBoxLayout(languageBox_);
    languageLayout->addWidget(language_);

    appearanceBox_ = new QGroupBox;
    theme_ = new QComboBox;
    for (const char* code : {"system", "light", "dark"}) theme_->addItem(QString(), QString::fromLatin1(code));
    theme_->setCurrentIndex(std::max(0, theme_->findData(savedTheme())));
    auto* appearanceLayout = new QVBoxLayout(appearanceBox_);
    appearanceLayout->addWidget(theme_);

    // The font: the first entry is the system one, then every family that can show Latin text, each written in its own face.
    // A change is applied to the whole program as it is made, and given back if the window is cancelled.
    fontBox_ = new QGroupBox;
    fontFamily_ = new QComboBox;
    fontFamily_->setMaxVisibleItems(16);
    fontFamily_->addItem(QString(), QString());
    for (const QString& family : QFontDatabase::families()) {
        if (!QFontDatabase::writingSystems(family).contains(QFontDatabase::Latin)) continue;
        fontFamily_->addItem(family, family);
        fontFamily_->setItemData(fontFamily_->count() - 1, QFont(family), Qt::FontRole);
    }
    fontSize_ = new QSpinBox;
    fontSize_->setRange(6, 32);
    fontSize_->setSuffix(QStringLiteral(" pt"));
    fontFamilyLabel_ = new QLabel;
    fontSizeLabel_ = new QLabel;
    fontReset_ = new QPushButton;
    fontAtOpening_ = savedFont();
    const int systemSize = systemFont().pointSize() > 0 ? systemFont().pointSize() : 9;
    fontFamily_->setCurrentIndex(std::max(0, fontFamily_->findData(fontAtOpening_.family)));
    fontSize_->setValue(fontAtOpening_.pointSize > 0 ? fontAtOpening_.pointSize : systemSize);
    auto* fontRow = new QHBoxLayout;
    fontRow->addWidget(fontFamilyLabel_);
    fontRow->addWidget(fontFamily_, 1);
    fontRow->addWidget(fontSizeLabel_);
    fontRow->addWidget(fontSize_);
    fontRow->addWidget(fontReset_);
    auto* fontLayout = new QVBoxLayout(fontBox_);
    fontLayout->addLayout(fontRow);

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

    indexBox_ = new QGroupBox;
    autoIndex_ = new QCheckBox;
    autoIndex_->setChecked(autoIndexUpdate());
    auto* indexLayout = new QVBoxLayout(indexBox_);
    indexLayout->addWidget(autoIndex_);
    exiftoolBox_ = new QGroupBox;
    exiftoolNote_ = new QLabel;
    exiftoolNote_->setWordWrap(true);
    exiftool_ = new QLineEdit(exiftoolSetting());
    exiftoolButton_ = new QPushButton;
    exiftoolState_ = new QLabel;
    exiftoolState_->setWordWrap(true);
    auto* exiftoolRow = new QHBoxLayout;
    exiftoolRow->addWidget(exiftool_, 1);
    exiftoolRow->addWidget(exiftoolButton_);
    auto* exiftoolLayout = new QVBoxLayout(exiftoolBox_);
    exiftoolLayout->addWidget(exiftoolNote_);
    exiftoolLayout->addLayout(exiftoolRow);
    exiftoolLayout->addWidget(exiftoolState_);
    connect(exiftoolButton_, &QPushButton::clicked, this, &PreferencesDialog::chooseExiftool);
    connect(exiftool_, &QLineEdit::editingFinished, this, &PreferencesDialog::refreshExiftool);
    sidecarsBox_ = new QGroupBox;
    preferLabel_ = new QLabel;
    preferLabel_->setWordWrap(true);
    prefer_ = new QComboBox;
    prefer_->addItem(QString(), QString());   // the most recently written sidecar wins
    for (const QString& id : allSidecarProviders()) prefer_->addItem(QString(), id);
    prefer_->addItem(QString(), QStringLiteral("digikam"));   // digiKam's own library, when it is read
    prefer_->setCurrentIndex(std::max(0, prefer_->findData(preferredSidecar())));
    // The sources of the library, the same choice as the indexing window (the same settings): the sidecar readers ticked, digiKam's
    // own library, and which one counts when two disagree.
    const QStringList chosenReaders = savedProviders();
    const auto readerBox = [&](const QString& id) {
        auto* b = new QCheckBox;
        b->setChecked(chosenReaders.contains(id));
        return b;
    };
    darktable_ = readerBox(QStringLiteral("darktable"));
    xmp_ = readerBox(QStringLiteral("xmp"));
    dxo_ = readerBox(QStringLiteral("dxo"));
    lightcraft_ = readerBox(QStringLiteral("lightcraft"));
    rawtherapee_ = readerBox(QStringLiteral("rawtherapee"));
    art_ = readerBox(QStringLiteral("art"));
    sidecarsLabel_ = new QLabel;
    sidecarsLabel_->setWordWrap(true);
    digikam_ = new QCheckBox;
    digikam_->setChecked(digikamEnabled());
    digikamBase_ = new QLineEdit(digikamBaseChoice());
    digikamBase_->setObjectName(QStringLiteral("digikamBase"));
    digikamButton_ = new QPushButton;
    digikamState_ = new QLabel;
    digikamState_->setWordWrap(true);
    digikamRoots_ = new QPlainTextEdit(digikamRootsText());
    digikamRoots_->setFixedHeight(54);
    auto* sidecarsLayout = new QVBoxLayout(sidecarsBox_);
    sidecarsLayout->addWidget(sidecarsLabel_);
    auto* readerRow = new QHBoxLayout;
    for (QCheckBox* b : {darktable_, xmp_, dxo_, lightcraft_, rawtherapee_, art_}) readerRow->addWidget(b);
    readerRow->addStretch(1);
    sidecarsLayout->addLayout(readerRow);
    sidecarsLayout->addWidget(digikam_);
    auto* digikamRow = new QHBoxLayout;
    digikamRow->addWidget(digikamBase_, 1);
    digikamRow->addWidget(digikamButton_);
    sidecarsLayout->addLayout(digikamRow);
    sidecarsLayout->addWidget(digikamState_);
    sidecarsLayout->addWidget(digikamRoots_);
    sidecarsLayout->addWidget(preferLabel_);
    sidecarsLayout->addWidget(prefer_);
    connect(digikamButton_, &QPushButton::clicked, this, &PreferencesDialog::chooseDigikam);
    connect(digikamBase_, &QLineEdit::editingFinished, this, &PreferencesDialog::refreshDigikam);
    connect(digikam_, &QCheckBox::toggled, this, &PreferencesDialog::refreshDigikam);

    csvBox_ = new QGroupBox;
    csvLabel_ = new QLabel;
    csvLabel_->setWordWrap(true);
    csv_ = new QComboBox;
    csv_->addItem(QString(), static_cast<int>(CsvFormat::International));
    csv_->addItem(QString(), static_cast<int>(CsvFormat::French));
    csv_->setCurrentIndex(csv_->findData(static_cast<int>(csvFormat())));
    auto* csvLayout = new QVBoxLayout(csvBox_);
    csvLayout->addWidget(csvLabel_);
    csvLayout->addWidget(csv_);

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
    shell_ = new QCheckBox;
    shell_->setChecked(shellIntegrationInstalled(places_));
    auto* shellLayout = new QVBoxLayout(shellBox_);
    shellLayout->addWidget(shell_);
    contexts_ = new ContextRulesEditor(engine, engine ? engine->contextRules() : savedContextRules());
    rulesAtOpening_ = contextRulesToJson(contexts_->rules());

    ok_ = new QPushButton;
    ok_->setDefault(true);
    cancel_ = new QPushButton;
    auto* buttons = new QHBoxLayout;
    buttons->addStretch(1);
    buttons->addWidget(ok_);
    buttons->addWidget(cancel_);
    // One page per theme; a page is its boxes from the top, the rest left empty.
    const auto page = [](std::initializer_list<QWidget*> boxes) {
        auto* w = new QWidget;
        auto* column = new QVBoxLayout(w);
        for (QWidget* box : boxes) column->addWidget(box);
        column->addStretch(1);
        return w;
    };
    tabs_ = new QTabWidget;
    tabs_->addTab(page({languageBox_, appearanceBox_, fontBox_, csvBox_}), QString());
    // The Indexing page is the tallest: it scrolls in a small window instead of squeezing its boxes into each other.
    auto* indexing = new QScrollArea;
    indexing->setWidgetResizable(true);
    indexing->setFrameShape(QFrame::NoFrame);
    indexing->setWidget(page({catalogBox_, indexBox_, sidecarsBox_, exiftoolBox_}));
    tabs_->addTab(indexing, QString());
    contextsPage_ = new QWidget;
    auto* contextsLayout = new QVBoxLayout(contextsPage_);
    contextsLayout->addWidget(contexts_);
    tabs_->addTab(contextsPage_, QString());
    tabs_->addTab(page({updatesBox_}), QString());
    tabs_->addTab(page({shellBox_}), QString());
    tabs_->setTabVisible(4, shellIntegrationSupported());
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(tabs_, 1);
    layout->addLayout(buttons);
    resize(860, 580);

    connect(fontFamily_, qOverload<int>(&QComboBox::currentIndexChanged), this, &PreferencesDialog::previewFont);
    connect(fontSize_, qOverload<int>(&QSpinBox::valueChanged), this, &PreferencesDialog::previewFont);
    connect(fontReset_, &QPushButton::clicked, this, &PreferencesDialog::resetFont);
    connect(browse_, &QPushButton::clicked, this, &PreferencesDialog::chooseDirectory);
    connect(reset_, &QPushButton::clicked, this, [this] { directory_->setText(QDir::toNativeSeparators(defaultCatalogDirectory())); });
    connect(check_, &QCheckBox::toggled, prereleases_, &QWidget::setEnabled);
    connect(checkNow_, &QPushButton::clicked, this, &PreferencesDialog::checkNowRequested);
    connect(ok_, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancel_, &QPushButton::clicked, this, &QDialog::reject);
    retranslate();
    refreshExiftool();
}

void PreferencesDialog::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && ok_) retranslate();
    QDialog::changeEvent(event);
}

void PreferencesDialog::retranslate() {
    setWindowTitle(tr("Settings"));
    tabs_->setTabText(0, tr("Language and appearance"));
    tabs_->setTabText(1, tr("Indexing"));
    tabs_->setTabText(2, tr("Contexts"));
    tabs_->setTabText(3, tr("Updates"));
    tabs_->setTabText(4, tr("File manager"));
    sidecarsBox_->setTitle(tr("Sources of the library"));
    sidecarsLabel_->setText(tr("What feeds the library of each photo (ratings, labels, keywords, positions). The same choice as in the indexing "
                               "window; it applies at the next update of the index."));
    darktable_->setText(QStringLiteral("darktable"));
    xmp_->setText(QStringLiteral("XMP"));
    dxo_->setText(QStringLiteral("DxO PhotoLab"));
    lightcraft_->setText(QStringLiteral("Lightcraft"));
    rawtherapee_->setText(QStringLiteral("RawTherapee"));
    art_->setText(QStringLiteral("ART"));
    digikam_->setText(tr("Also read the library of digiKam (read only)"));
    digikamButton_->setText(tr("Choose..."));
    digikamRoots_->setPlaceholderText(tr("A collection of digiKam not found? One line per collection: as digiKam writes it = where it is here "
                                         "(for example /Photos=/media/me/disk/Photos)"));
    refreshDigikam();
    csvBox_->setTitle(tr("CSV export"));
    csvLabel_->setText(tr("The format of the files that File, Export the table as CSV writes."));
    csv_->setItemText(0, tr("International: comma between the cells, decimal point"));
    csv_->setItemText(1, tr("French: semicolon between the cells, decimal comma (opens in Excel)"));
    languageBox_->setTitle(tr("Language"));
    appearanceBox_->setTitle(tr("Appearance"));
    theme_->setItemText(0, tr("Follow the system"));
    theme_->setItemText(1, tr("Light"));
    theme_->setItemText(2, tr("Dark"));
    fontBox_->setTitle(tr("Font"));
    fontFamily_->setItemText(0, tr("System font"));
    fontFamilyLabel_->setText(tr("Family:"));
    fontSizeLabel_->setText(tr("Size:"));
    fontReset_->setText(tr("Default"));
    fontBox_->setToolTip(tr("The whole program changes as soon as a family or a size is picked; Cancel gives the previous font back."));
    catalogBox_->setTitle(tr("Catalogs"));
    catalogNote_->setText(tr("The folder where a new catalog is proposed. By default, a \"catalog\" folder next to the program when it can be "
                             "written, otherwise the personal data folder."));
    browse_->setText(tr("Choose..."));
    reset_->setText(tr("Default"));
    indexBox_->setTitle(tr("Indexing"));
    autoIndex_->setText(tr("Update the index when the program starts"));
    exiftoolBox_->setTitle(tr("ExifTool"));
    exiftoolNote_->setText(tr("The program that reads the shooting data of the photos. The one shipped with Sillage is used by default on Windows; "
                              "choose another program, or type \"exiftool\" to use the one on the PATH."));
    exiftoolButton_->setText(tr("Choose..."));
    preferLabel_->setText(tr("When two sources of a photo disagree (a rating of 4 in one, 2 in the other), which one counts? Applies at the next "
                             "update of the index."));
    prefer_->setItemText(0, tr("The most recently written one"));
    const QStringList sidecarNames = {QStringLiteral("darktable"), QStringLiteral("XMP"), QStringLiteral("DxO PhotoLab"), QStringLiteral("Lightcraft"),
                                      QStringLiteral("RawTherapee"), QStringLiteral("ART")};
    for (int i = 0; i < sidecarNames.size(); ++i) prefer_->setItemText(i + 1, tr("Always %1 (my main cataloguer)").arg(sidecarNames[i]));
    prefer_->setItemText(sidecarNames.size() + 1, tr("Always %1 (my main cataloguer)").arg(QStringLiteral("digiKam")));
    prefer_->setToolTip(tr("The default follows the last software used. Choose one program if it is the one the work is done in: its sidecar then "
                           "wins whenever it states the field, and the others fill in what it leaves empty."));
    autoIndex_->setToolTip(tr("In the background: only the photos that are new or changed in the watched folders are read, and the window stays "
                              "usable. Nothing is asked."));
    updatesBox_->setTitle(tr("New versions"));
    check_->setText(tr("Look for a new version once a day (asks GitHub; nothing else is sent)"));
    prereleases_->setText(tr("Also tell me about beta and release candidates (otherwise final versions only)"));
    checkNow_->setText(tr("Check now"));
    shellBox_->setTitle(tr("File manager"));
    shell_->setText(tr("Offer \"Add to Sillage\" in the right-click menu of folders"));
    shell_->setToolTip(tr("A right-click on a folder can offer \"Add to Sillage\": it opens the indexing window with that folder."));
    ok_->setText(tr("OK"));
    cancel_->setText(tr("Cancel"));
}

// What the boxes say: the system font while the family is the first entry, and the system size while the size is the one the
// system gives, so a person who never touches them keeps following the system.
FontChoice PreferencesDialog::fontChoice() const {
    const int systemSize = systemFont().pointSize() > 0 ? systemFont().pointSize() : 9;
    FontChoice choice;
    choice.family = fontFamily_->currentData().toString();
    choice.pointSize = fontSize_->value() == systemSize ? 0 : fontSize_->value();
    return choice;
}

void PreferencesDialog::previewFont() { applyFont(fontChoice()); }

void PreferencesDialog::resetFont() {
    fontFamily_->setCurrentIndex(0);  // each change below previews itself
    fontSize_->setValue(systemFont().pointSize() > 0 ? systemFont().pointSize() : 9);
}

void PreferencesDialog::chooseDirectory() {
    const QString dir = QFileDialog::getExistingDirectory(this, tr("Catalogs folder"), directory_->text());
    if (!dir.isEmpty()) directory_->setText(QDir::toNativeSeparators(dir));
}

// The entry follows the box: written when ticked, removed when unticked. Nothing is touched when the box was left as it was.
void PreferencesDialog::chooseExiftool() {
    const QString path = QFileDialog::getOpenFileName(this, tr("ExifTool program"), exiftool_->text());
    if (path.isEmpty()) return;
    exiftool_->setText(path);
    refreshExiftool();
}

void PreferencesDialog::chooseDigikam() {
    const QString start = digikamBase_->text().isEmpty() ? QDir::homePath() : digikamBase_->text();
    const QString path = QFileDialog::getOpenFileName(this, tr("digiKam base"), start, tr("digiKam base (digikam4.db);;All files (*)"));
    if (path.isEmpty()) return;
    digikamBase_->setText(path);
    refreshDigikam();
}

void PreferencesDialog::refreshDigikam() {
    const QString base = digikamBase_->text().trimmed();
    if (base.isEmpty())
        digikamState_->setText(tr("No digiKam found on this computer. If you use it, choose its base file (digikam4.db)."));
    else if (!QFileInfo(base).isFile())
        digikamState_->setText(tr("This file does not exist."));
    else if (digikam_->isChecked())
        digikamState_->setText(tr("The library of digiKam is read at each update: ratings, labels, keywords and positions. Nothing is changed in digiKam."));
    else
        digikamState_->setText(tr("digiKam found. Tick the box to read its library too (read only, nothing is changed in digiKam)."));
}

QStringList PreferencesDialog::sidecarChoice() const {
    QStringList list;
    if (darktable_->isChecked()) list << QStringLiteral("darktable");
    if (xmp_->isChecked()) list << QStringLiteral("xmp");
    if (dxo_->isChecked()) list << QStringLiteral("dxo");
    if (lightcraft_->isChecked()) list << QStringLiteral("lightcraft");
    if (rawtherapee_->isChecked()) list << QStringLiteral("rawtherapee");
    if (art_->isChecked()) list << QStringLiteral("art");
    return list;
}

void PreferencesDialog::refreshExiftool() {
    exiftoolState_->setText(tr("Looking for ExifTool (the first start can take a few seconds)..."));
    const int token = ++exiftoolCheck_;
    probeExiftool(this, exiftool_->text(), [this, token](bool found, const QString& detail) {
        if (token != exiftoolCheck_) return;
        exiftoolState_->setText(found ? tr("%1 found.").arg(detail)
                                      : tr("ExifTool not found: choose the program above, or install it (exiftool.org)."));
    });
}

void PreferencesDialog::applyShellChoice() {
    if (!shellIntegrationSupported() || shell_->isChecked() == shellIntegrationInstalled(places_)) return;
    QString error;
    if (shell_->isChecked()) {
        // The entry is written in the language of the window at this moment.
        if (!installShellIntegration(QCoreApplication::applicationFilePath(), tr("Add to Sillage"), places_, &error)) {
            QMessageBox::warning(this, windowTitle(), tr("The menu entry could not be written: %1").arg(error));
        }
    } else if (!removeShellIntegration(places_, &error)) {
        QMessageBox::warning(this, windowTitle(), tr("The menu entry could not be removed: %1").arg(error));
    }
}

void PreferencesDialog::reject() {
    applyFont(fontAtOpening_);
    QDialog::reject();
}

void PreferencesDialog::showContexts() { tabs_->setCurrentWidget(contextsPage_); }

void PreferencesDialog::accept() {
    // A context without a name is refused before anything is kept, and the person is brought to the page that says so.
    if (!contexts_->validate()) {
        showContexts();
        return;
    }
    saveFont(fontChoice());
    applyFont(fontChoice());
    const QString code = language_->currentData().toString();
    if (code != initialLanguage()) applyLanguage(code);
    if (theme_->currentData().toString() != savedTheme()) applyTheme(theme_->currentData().toString());
    // The default folder is stored as "no choice", so a program moved elsewhere follows its own folder.
    const QString chosen = QDir::cleanPath(QDir::fromNativeSeparators(directory_->text()));
    setCatalogDirectory(chosen == QDir::cleanPath(defaultCatalogDirectory()) ? QString() : chosen);
    setAutoIndexUpdate(autoIndex_->isChecked());
    setPreferredSidecar(prefer_->currentData().toString());
    saveSidecarProviders(sidecarChoice());
    saveDigikamRootsText(digikamRoots_->toPlainText());
    saveDigikamChoice(digikam_->isChecked() && QFileInfo(digikamBase_->text().trimmed()).isFile(), digikamBase_->text());
    setCsvFormat(static_cast<CsvFormat>(csv_->currentData().toInt()));
    saveExiftoolSetting(exiftool_->text());
    changedRules_ = contextRulesToJson(contexts_->rules()) != rulesAtOpening_;
    if (changedRules_) saveContextRules(contexts_->rules());
    UpdateSettings updates = updateSettings();
    updates.check = check_->isChecked();
    updates.prereleases = prereleases_->isChecked();
    saveUpdateSettings(updates);
    applyShellChoice();
    QDialog::accept();
}

}  // namespace sillage::app

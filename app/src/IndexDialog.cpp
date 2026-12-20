// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "IndexDialog.h"

#include <QCheckBox>
#include <QDir>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QLocale>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QVBoxLayout>

#include "FolderPicker.h"
#include "PathText.h"
#include "sillage/catalog.h"
#include "sillage/database.h"
#include "sillage/exiftool_session.h"

namespace sillage::app {

namespace {
constexpr int kPendingRole = Qt::UserRole + 1;  // a folder the person added, not yet in the catalog
}

QStringList allSidecarProviders() {
    return {QStringLiteral("darktable"), QStringLiteral("xmp"), QStringLiteral("dxo"), QStringLiteral("lightcraft"), QStringLiteral("rawtherapee"), QStringLiteral("art")};
}

// digiKam's library is a source like the sidecars: it can be the one to trust, but it is not one of the ticked readers.
static bool isPreferable(const QString& id) { return allSidecarProviders().contains(id) || id == QLatin1String("digikam"); }

QString preferredSidecar() {
    const QString id = QSettings().value(QStringLiteral("sidecarPrefer")).toString();
    return isPreferable(id) ? id : QString();
}

void setPreferredSidecar(const QString& id) { QSettings().setValue(QStringLiteral("sidecarPrefer"), isPreferable(id) ? id : QString()); }

QString detectedDigikamBase(const QStringList& rcFiles) {
    QStringList files = rcFiles;
    if (files.isEmpty()) {
        // Where digiKam writes its configuration: ~/.config (Linux), %LOCALAPPDATA% (Windows), Library/Preferences (macOS), and the Flatpak one.
        files << QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/digikamrc")
              << QDir::homePath() + QStringLiteral("/Library/Preferences/digikamrc")
              << QDir::homePath() + QStringLiteral("/.var/app/org.kde.digikam/config/digikamrc");
    }
    for (const QString& file : files) {
        if (!QFileInfo::exists(file)) continue;
        QSettings rc(file, QSettings::IniFormat);
        rc.beginGroup(QStringLiteral("Database Settings"));
        // Only a SQLite base is read: a MySQL one lives on a server, not in a file.
        if (rc.value(QStringLiteral("Database Type")).toString() != QLatin1String("QSQLITE")) continue;
        const QString folder = rc.value(QStringLiteral("Database Name")).toString();
        if (folder.isEmpty()) continue;
        const QString base = QDir(folder).filePath(QStringLiteral("digikam4.db"));
        if (QFileInfo(base).isFile()) return QDir::cleanPath(base);
    }
    return QString();
}

bool digikamEnabled() { return QSettings().value(QStringLiteral("digikamOn"), false).toBool(); }

QString digikamBaseChoice() {
    const QString chosen = QSettings().value(QStringLiteral("digikamBase")).toString().trimmed();
    return chosen.isEmpty() ? detectedDigikamBase() : chosen;
}

void saveDigikamChoice(bool on, const QString& base) {
    QSettings settings;
    settings.setValue(QStringLiteral("digikamOn"), on);
    const QString typed = base.trimmed();
    settings.setValue(QStringLiteral("digikamBase"), typed == detectedDigikamBase() ? QString() : typed);
}

QString digikamRootsText() { return QSettings().value(QStringLiteral("digikamRoots")).toString(); }

void saveDigikamRootsText(const QString& text) { QSettings().setValue(QStringLiteral("digikamRoots"), text.trimmed()); }

QStringList digikamRootLines(const QString& text) {
    QStringList lines;
    for (const QString& raw : text.split(QLatin1Char('\n'))) {
        const QString line = raw.trimmed();
        if (line.indexOf(QLatin1Char('=')) > 0) lines << line;
    }
    return lines;
}

void saveSidecarProviders(const QStringList& providers) { QSettings().setValue(QStringLiteral("indexProviders"), providers); }

QString savedDigikamBase() {
    if (!digikamEnabled()) return QString();
    const QString base = digikamBaseChoice();
    return QFileInfo(base).isFile() ? base : QString();
}

QStringList savedProviders() {
    QSettings settings;
    QStringList list = settings.value(QStringLiteral("indexProviders"), allSidecarProviders()).toStringList();
    // ART came after the other readers: a list saved before it existed gets it once, so the sidecars of ART are read without
    // a visit to the settings. Unticking it afterwards sticks. An empty list (the library switched off) stays empty.
    if (!settings.value(QStringLiteral("indexProvidersArtOffered"), false).toBool()) {
        if (!list.isEmpty() && !list.contains(QStringLiteral("art"))) {
            list << QStringLiteral("art");
            settings.setValue(QStringLiteral("indexProviders"), list);
        }
        settings.setValue(QStringLiteral("indexProvidersArtOffered"), true);
    }
    return list;
}

bool autoIndexUpdate() { return QSettings().value(QStringLiteral("indexAutoUpdate"), false).toBool(); }

void setAutoIndexUpdate(bool on) { QSettings().setValue(QStringLiteral("indexAutoUpdate"), on); }

IndexRequest savedIndexRequest(const QString& catalog) {
    IndexRequest request;
    request.catalog = catalog;
    request.providers = savedProviders();
    request.preferredSidecar = preferredSidecar();
    request.digikamBase = savedDigikamBase();
    if (!request.digikamBase.isEmpty()) request.digikamRoots = digikamRootLines(digikamRootsText());
    const QString binary = QSettings().value(QStringLiteral("exiftool"), QStringLiteral("exiftool")).toString().trimmed();
    request.exiftool = binary == QStringLiteral("exiftool") ? QString() : binary;
    return request;
}

IndexDialog::IndexDialog(const QString& catalog, QWidget* parent) : QDialog(parent) {
    const QSettings settings;
    catalog_ = new QLineEdit(catalog);
    catalogButton_ = new QPushButton;
    folders_ = new QListWidget;
    folders_->setSelectionMode(QAbstractItemView::SingleSelection);
    addButton_ = new QPushButton;
    removeButton_ = new QPushButton;
    removeButton_->setEnabled(false);

    const QStringList chosen = savedProviders();
    const auto box = [&](const QString& id) {
        auto* b = new QCheckBox;
        b->setChecked(chosen.contains(id));
        return b;
    };
    darktable_ = box(QStringLiteral("darktable"));
    xmp_ = box(QStringLiteral("xmp"));
    dxo_ = box(QStringLiteral("dxo"));
    lightcraft_ = box(QStringLiteral("lightcraft"));
    rawtherapee_ = box(QStringLiteral("rawtherapee"));
    art_ = box(QStringLiteral("art"));
    exiftool_ = new QLineEdit(exiftoolSetting());
    exiftoolButton_ = new QPushButton;
    exiftoolState_ = new QLabel;
    digikamLabel_ = new QLabel;
    digikam_ = new QCheckBox;
    digikam_->setChecked(digikamEnabled());
    digikamBase_ = new QLineEdit(digikamBaseChoice());
    digikamBase_->setObjectName(QStringLiteral("digikamBase"));
    digikamButton_ = new QPushButton;
    digikamState_ = new QLabel;
    digikamState_->setWordWrap(true);
    digikamRoots_ = new QPlainTextEdit(digikamRootsText());
    digikamRoots_->setFixedHeight(54);
    result_ = new QLabel;
    result_->setWordWrap(true);
    startButton_ = new QPushButton;
    startButton_->setDefault(true);
    closeButton_ = new QPushButton;
    catalogLabel_ = new QLabel;
    foldersLabel_ = new QLabel;
    providersLabel_ = new QLabel;
    exiftoolLabel_ = new QLabel;

    auto* grid = new QGridLayout;
    grid->addWidget(catalogLabel_, 0, 0);
    grid->addWidget(catalog_, 0, 1);
    grid->addWidget(catalogButton_, 0, 2);
    grid->addWidget(foldersLabel_, 1, 0, Qt::AlignTop);
    grid->addWidget(folders_, 1, 1, 2, 1);
    grid->addWidget(addButton_, 1, 2, Qt::AlignTop);
    grid->addWidget(removeButton_, 2, 2, Qt::AlignTop);
    auto* providerRow = new QHBoxLayout;
    for (QCheckBox* b : {darktable_, xmp_, dxo_, lightcraft_, rawtherapee_, art_}) providerRow->addWidget(b);
    providerRow->addStretch(1);
    grid->addWidget(providersLabel_, 3, 0);
    grid->addLayout(providerRow, 3, 1, 1, 2);
    // digiKam's own library: a choice the person makes, offered when digiKam is found on this computer.
    grid->addWidget(digikamLabel_, 4, 0);
    grid->addWidget(digikam_, 4, 1, 1, 2);
    grid->addWidget(digikamBase_, 5, 1);
    grid->addWidget(digikamButton_, 5, 2);
    grid->addWidget(digikamState_, 6, 1, 1, 2);
    grid->addWidget(digikamRoots_, 7, 1, 1, 2);
    grid->addWidget(exiftoolLabel_, 8, 0);
    grid->addWidget(exiftool_, 8, 1);
    grid->addWidget(exiftoolButton_, 8, 2);
    grid->addWidget(exiftoolState_, 9, 1, 1, 2);
    grid->setColumnStretch(1, 1);

    auto* buttons = new QHBoxLayout;
    buttons->addStretch(1);
    buttons->addWidget(startButton_);
    buttons->addWidget(closeButton_);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(grid);
    layout->addWidget(result_);
    layout->addLayout(buttons);

    connect(catalogButton_, &QPushButton::clicked, this, &IndexDialog::chooseCatalog);
    connect(catalog_, &QLineEdit::editingFinished, this, &IndexDialog::refreshWatched);
    connect(addButton_, &QPushButton::clicked, this, &IndexDialog::addFolder);
    connect(removeButton_, &QPushButton::clicked, this, &IndexDialog::removeFolder);
    connect(folders_, &QListWidget::currentRowChanged, this, [this] {
        const QListWidgetItem* item = folders_->currentItem();
        removeButton_->setEnabled(item && item->data(kPendingRole).toBool());
    });
    connect(exiftoolButton_, &QPushButton::clicked, this, &IndexDialog::chooseExiftool);
    connect(digikamButton_, &QPushButton::clicked, this, &IndexDialog::chooseDigikam);
    connect(digikamBase_, &QLineEdit::editingFinished, this, &IndexDialog::refreshDigikam);
    connect(digikam_, &QCheckBox::toggled, this, &IndexDialog::refreshDigikam);
    connect(exiftool_, &QLineEdit::editingFinished, this, &IndexDialog::refreshExiftool);
    connect(startButton_, &QPushButton::clicked, this, &IndexDialog::start);
    connect(closeButton_, &QPushButton::clicked, this, &QDialog::reject);

    retranslate();
    refreshWatched();
    refreshExiftool();
    refreshDigikam();
    resize(640, 560);
}

void IndexDialog::retranslate() {
    setWindowTitle(tr("Index photos"));
    catalogLabel_->setText(tr("Catalog:"));
    catalogButton_->setText(tr("Choose..."));
    foldersLabel_->setText(tr("Folders:"));
    addButton_->setText(tr("Add folders..."));
    removeButton_->setText(tr("Remove"));
    providersLabel_->setText(tr("Sidecars:"));
    darktable_->setText(QStringLiteral("darktable"));
    xmp_->setText(QStringLiteral("XMP"));
    dxo_->setText(QStringLiteral("DxO PhotoLab"));
    lightcraft_->setText(QStringLiteral("Lightcraft"));
    rawtherapee_->setText(QStringLiteral("RawTherapee"));
    art_->setText(QStringLiteral("ART"));
    exiftoolLabel_->setText(tr("ExifTool:"));
    exiftoolButton_->setText(tr("Choose..."));
    digikamLabel_->setText(tr("digiKam:"));
    digikam_->setText(tr("Also read the library of digiKam (read only)"));
    digikam_->setToolTip(tr("digiKam keeps ratings, labels, keywords and positions in its own base, and writes them into the photo files only if "
                            "asked to. Sillage reads that base without changing anything: sidecars still come first, digiKam fills what they "
                            "do not say."));
    digikamButton_->setText(tr("Choose..."));
    digikamRoots_->setPlaceholderText(tr("A collection of digiKam not found? One line per collection: as digiKam writes it = where it is here "
                                         "(for example /Photos=/media/me/disk/Photos)"));
    startButton_->setText(tr("Start"));
    closeButton_->setText(tr("Cancel"));
    refreshExiftool();
    refreshDigikam();
}

void IndexDialog::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && startButton_) retranslate();
    QDialog::changeEvent(event);
}

void IndexDialog::chooseCatalog() {
    const QString path = QFileDialog::getSaveFileName(this, tr("Catalog to index into"), catalog_->text(),
                                                      tr("Catalogs (*.db *.sqlite);;All files (*)"), nullptr, QFileDialog::DontConfirmOverwrite);
    if (path.isEmpty()) return;
    catalog_->setText(path);
    refreshWatched();
}

void IndexDialog::addFolder() {
    const QString start = folders_->count() ? folders_->item(folders_->count() - 1)->text() : QString();
    addFolders(chooseFolders(this, tr("Add folders"), start));
}

void IndexDialog::addFolders(const QStringList& folders) {
    for (const QString& dir : folders) {
        if (dir.isEmpty() || !QFileInfo(dir).isDir()) continue;
        bool known = false;
        for (int i = 0; i < folders_->count(); ++i) known = known || samePath(folders_->item(i)->text(), dir);
        if (known) continue;
        auto* item = new QListWidgetItem(QDir::toNativeSeparators(dir));
        item->setData(kPendingRole, true);
        folders_->addItem(item);
    }
}

void IndexDialog::removeFolder() {
    QListWidgetItem* item = folders_->currentItem();
    if (item && item->data(kPendingRole).toBool()) delete folders_->takeItem(folders_->row(item));
}

void IndexDialog::chooseExiftool() {
    const QString path = QFileDialog::getOpenFileName(this, tr("ExifTool program"), exiftool_->text());
    if (path.isEmpty()) return;
    exiftool_->setText(path);
    refreshExiftool();
}

void IndexDialog::chooseDigikam() {
    const QString start = digikamBase_->text().isEmpty() ? QDir::homePath() : digikamBase_->text();
    const QString path = QFileDialog::getOpenFileName(this, tr("digiKam base"), start, tr("digiKam base (digikam4.db);;All files (*)"));
    if (path.isEmpty()) return;
    digikamBase_->setText(path);
    refreshDigikam();
}

// Tells what the person has in front of them: digiKam found (and offered), not found, or a base that is not there.
void IndexDialog::refreshDigikam() {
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

// The folders the catalog already watches are listed first, in plain text; what the person adds comes after.
void IndexDialog::refreshWatched() {
    QStringList pending = pendingFolders();
    folders_->clear();
    const QString path = catalog_->text().trimmed();
    if (!path.isEmpty() && QFileInfo::exists(path)) {
        std::string error;
        if (auto db = Database::open(QDir::cleanPath(path).toStdString(), Database::Mode::ReadOnly, &error)) {
            Catalog catalog(*db);
            for (const FolderRow& f : catalog.activeFolders()) {
                const QString folder = QString::fromStdString(f.path);
                auto* item = new QListWidgetItem(shownPath(f.path));
                item->setData(kPendingRole, false);
                folders_->addItem(item);
                pending.removeIf([&](const QString& p) { return samePath(p, folder); });
            }
        }
    }
    for (const QString& folder : pending) {
        auto* item = new QListWidgetItem(folder);
        item->setData(kPendingRole, true);
        folders_->addItem(item);
    }
}

void IndexDialog::refreshExiftool() {
    if (!exiftoolState_) return;
    exiftoolState_->setText(tr("Looking for ExifTool (the first start can take a few seconds)..."));
    const int token = ++exiftoolCheck_;
    probeExiftool(this, exiftool_->text(), [this, token](bool found, const QString& detail) {
        if (token != exiftoolCheck_) return;  // a newer check is running
        exiftoolState_->setText(found ? tr("%1 found.").arg(detail)
                                      : tr("ExifTool not found: choose the program above, or install it (exiftool.org)."));
    });
}

QStringList IndexDialog::providers() const {
    QStringList list;
    if (darktable_->isChecked()) list << QStringLiteral("darktable");
    if (xmp_->isChecked()) list << QStringLiteral("xmp");
    if (dxo_->isChecked()) list << QStringLiteral("dxo");
    if (lightcraft_->isChecked()) list << QStringLiteral("lightcraft");
    if (rawtherapee_->isChecked()) list << QStringLiteral("rawtherapee");
    if (art_->isChecked()) list << QStringLiteral("art");
    return list;
}

QStringList IndexDialog::pendingFolders() const {
    QStringList list;
    for (int i = 0; i < folders_->count(); ++i) {
        if (folders_->item(i)->data(kPendingRole).toBool()) list << folders_->item(i)->text();
    }
    return list;
}

void IndexDialog::start() {
    const QString catalog = QDir::cleanPath(catalog_->text().trimmed());
    if (catalog.isEmpty() || QFileInfo(catalog).isDir()) {
        result_->setText(tr("Choose the catalog file to index into."));
        return;
    }
    if (folders_->count() == 0) {
        result_->setText(tr("Add at least one folder to index."));
        return;
    }
    request_ = IndexRequest();
    request_.catalog = catalog;
    for (const QString& folder : pendingFolders()) request_.folders << QDir::cleanPath(folder);
    request_.providers = providers();
    request_.preferredSidecar = preferredSidecar();
    const QString binary = exiftool_->text().trimmed();
    request_.exiftool = binary == QStringLiteral("exiftool") ? QString() : binary;
    const QString digikam = digikamBase_->text().trimmed();
    if (digikam_->isChecked()) {
        if (!QFileInfo(digikam).isFile()) {
            result_->setText(tr("Choose the base file of digiKam (digikam4.db), or untick the box."));
            return;
        }
        request_.digikamBase = QDir::cleanPath(digikam);
    }

    saveDigikamRootsText(digikamRoots_->toPlainText());
    if (digikam_->isChecked()) request_.digikamRoots = digikamRootLines(digikamRoots_->toPlainText());
    saveDigikamChoice(digikam_->isChecked(), digikam);
    saveSidecarProviders(request_.providers);
    saveExiftoolSetting(binary);
    accept();
}

}  // namespace sillage::app

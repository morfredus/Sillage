// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "LibraryBases.h"

#include <QCheckBox>
#include <QDir>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QVBoxLayout>

namespace sillage::app {

namespace {

// Where digiKam writes its configuration: ~/.config (Linux), %LOCALAPPDATA% (Windows), Library/Preferences (macOS), and
// the Flatpak one. The configuration names the folder of the base.
QString detectedDigikam(QStringList rcFiles) {
    if (rcFiles.isEmpty()) {
        rcFiles << QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/digikamrc")
                << QDir::homePath() + QStringLiteral("/Library/Preferences/digikamrc")
                << QDir::homePath() + QStringLiteral("/.var/app/org.kde.digikam/config/digikamrc");
    }
    for (const QString& file : rcFiles) {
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

// darktable's configuration folder: %LOCALAPPDATA%/darktable (Windows), ~/.config/darktable (Linux and macOS), and the
// Flatpak one.
QString detectedDarktable(QStringList folders) {
    if (folders.isEmpty()) {
        folders << QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/darktable")
                << QDir::homePath() + QStringLiteral("/.config/darktable")
                << QDir::homePath() + QStringLiteral("/.var/app/org.darktable.Darktable/config/darktable");
    }
    for (const QString& folder : folders) {
        const QString base = QDir(folder).filePath(QStringLiteral("library.db"));
        if (QFileInfo(base).isFile()) return QDir::cleanPath(base);
    }
    return QString();
}

QString detectedLightroom(QStringList folders) {
    if (folders.isEmpty())
        folders << QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) + QStringLiteral("/Lightroom");
    for (const QString& folder : folders) {
        // Only the folder itself: its "Backups" subfolder holds older copies of the catalog.
        const QFileInfoList catalogs = QDir(folder).entryInfoList({QStringLiteral("*.lrcat")}, QDir::Files, QDir::Time);
        if (!catalogs.isEmpty()) return QDir::cleanPath(catalogs.first().absoluteFilePath());
    }
    return QString();
}

}  // namespace

const QList<LibraryBase>& libraryBases() {
    static const QList<LibraryBase> bases = {
        {QStringLiteral("digikam"), QStringLiteral("digikam"), QStringLiteral("digiKam"), QStringLiteral("digikam4.db")},
        {QStringLiteral("darktable"), QStringLiteral("darktable-db"), QStringLiteral("darktable"), QStringLiteral("library.db")},
        {QStringLiteral("lightroom"), QStringLiteral("lightroom"), QStringLiteral("Lightroom Classic"), QStringLiteral("*.lrcat")},
    };
    return bases;
}

const LibraryBase& libraryBase(const QString& key) {
    for (const LibraryBase& base : libraryBases())
        if (base.key == key) return base;
    return libraryBases().first();
}

QString detectedBase(const QString& key, const QStringList& places) {
    if (key == QLatin1String("darktable")) return detectedDarktable(places);
    if (key == QLatin1String("lightroom")) return detectedLightroom(places);
    return detectedDigikam(places);
}

bool baseEnabled(const QString& key) { return QSettings().value(key + QStringLiteral("On"), false).toBool(); }

QString baseChoice(const QString& key) {
    const QString chosen = QSettings().value(key + QStringLiteral("Base")).toString().trimmed();
    return chosen.isEmpty() ? detectedBase(key) : chosen;
}

void saveBaseChoice(const QString& key, bool on, const QString& base) {
    QSettings settings;
    settings.setValue(key + QStringLiteral("On"), on);
    const QString typed = base.trimmed();
    settings.setValue(key + QStringLiteral("Base"), typed == detectedBase(key) ? QString() : typed);
}

QString savedBase(const QString& key) {
    if (!baseEnabled(key)) return QString();
    const QString base = baseChoice(key);
    return QFileInfo(base).isFile() ? base : QString();
}

QString baseRootsText(const QString& key) { return QSettings().value(key + QStringLiteral("Roots")).toString(); }

void saveBaseRootsText(const QString& key, const QString& text) { QSettings().setValue(key + QStringLiteral("Roots"), text.trimmed()); }

QStringList rootLines(const QString& text) {
    QStringList lines;
    for (const QString& raw : text.split(QLatin1Char('\n'))) {
        const QString line = raw.trimmed();
        if (line.indexOf(QLatin1Char('=')) > 0) lines << line;
    }
    return lines;
}

LibraryBaseBox::LibraryBaseBox(const QString& key, QWidget* parent) : QWidget(parent), base_(libraryBase(key)) {
    box_ = new QCheckBox;
    box_->setChecked(baseEnabled(base_.key));
    path_ = new QLineEdit(baseChoice(base_.key));
    path_->setObjectName(base_.key + QStringLiteral("Base"));
    button_ = new QPushButton;
    state_ = new QLabel;
    state_->setObjectName(base_.key + QStringLiteral("State"));
    state_->setWordWrap(true);
    roots_ = new QPlainTextEdit(baseRootsText(base_.key));
    roots_->setFixedHeight(54);

    auto* row = new QHBoxLayout;
    row->addWidget(path_, 1);
    row->addWidget(button_);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(box_);
    layout->addLayout(row);
    layout->addWidget(state_);
    layout->addWidget(roots_);

    connect(button_, &QPushButton::clicked, this, &LibraryBaseBox::choose);
    connect(path_, &QLineEdit::editingFinished, this, &LibraryBaseBox::refresh);
    connect(box_, &QCheckBox::toggled, this, &LibraryBaseBox::refresh);
    retranslate();
}

bool LibraryBaseBox::isTicked() const { return box_->isChecked(); }
QString LibraryBaseBox::path() const { return path_->text().trimmed(); }
QString LibraryBaseBox::rootsText() const { return roots_->toPlainText(); }

QString LibraryBaseBox::problem() const {
    if (!isTicked() || QFileInfo(path()).isFile()) return QString();
    return tr("Choose the base file of %1 (%2), or untick the box.").arg(base_.name, base_.file);
}

void LibraryBaseBox::save() const {
    saveBaseRootsText(base_.key, roots_->toPlainText());
    saveBaseChoice(base_.key, isTicked() && QFileInfo(path()).isFile(), path_->text());
}

void LibraryBaseBox::showAsFound(const QString& invented) {
    path_->setText(invented);
    path_->setCursorPosition(0);
    state_->setText(tr("%1 found. Tick the box to read its library too (read only, nothing is changed in %1).").arg(base_.name));
    state_->setVisible(true);
}

void LibraryBaseBox::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && box_) retranslate();
    QWidget::changeEvent(event);
}

void LibraryBaseBox::retranslate() {
    // Lightroom's catalog is not documented by Adobe and was not tried on a real one: said on the box itself.
    box_->setText(base_.key == QLatin1String("lightroom")
                      ? tr("Also read the library of %1 (read only, not checked on a real catalog)").arg(base_.name)
                      : tr("Also read the library of %1 (read only)").arg(base_.name));
    box_->setToolTip(tr("%1 keeps ratings, labels, keywords and positions in its own base, and writes them into files only if asked to. "
                        "Sillage reads that base without changing anything: sidecars still come first, %1 fills what they do not say.")
                         .arg(base_.name));
    button_->setText(tr("Choose..."));
    roots_->setPlaceholderText(tr("A folder of %1 not found? One line per folder: as %1 writes it = where it is here "
                                  "(for example /Photos=/media/me/disk/Photos)").arg(base_.name));
    refresh();
}

void LibraryBaseBox::choose() {
    const QString start = path().isEmpty() ? QDir::homePath() : path();
    const QString chosen = QFileDialog::getOpenFileName(this, tr("Base of %1").arg(base_.name), start,
                                                        tr("Base of %1 (%2);;All files (*)").arg(base_.name, base_.file));
    if (chosen.isEmpty()) return;
    path_->setText(chosen);
    refresh();
}

// Tells what the person has in front of them: found (and offered), not found, or a file that is not there. An unticked
// program that is not on this computer takes one line only.
void LibraryBaseBox::refresh() {
    const QString base = path();
    const bool ticked = isTicked();
    if (base.isEmpty())
        state_->setText(tr("No %1 found on this computer. If you use it, choose its base file (%2).").arg(base_.name, base_.file));
    else if (!QFileInfo(base).isFile())
        state_->setText(tr("This file does not exist."));
    else if (ticked)
        state_->setText(tr("The library of %1 is read at each update. Close %1 during the update. Nothing is changed in it.").arg(base_.name));
    else
        state_->setText(tr("%1 found. Tick the box to read its library too (read only, nothing is changed in %1).").arg(base_.name));
    path_->setVisible(ticked);
    button_->setVisible(ticked);
    roots_->setVisible(ticked);
    state_->setVisible(ticked || !base.isEmpty());
}

}  // namespace sillage::app

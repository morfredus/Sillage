// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "FoldersDialog.h"

#include <QDateTime>
#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "PathText.h"
#include "sillage/catalog.h"
#include "sillage/database.h"

namespace sillage::app {

namespace {
constexpr int kIdRole = Qt::UserRole + 1;
constexpr int kRemovedRole = Qt::UserRole + 2;
constexpr int kMissingRole = Qt::UserRole + 3;

// Gone, as opposed to out of reach: the folder is not there while the one that held it is, and holds something. An unplugged
// USB key or external drive, or a share that does not answer, takes the parent with it (or leaves an empty mount point).
// A folder that is a whole Linux volume cannot be told apart: the question asked before erasing says so.
bool goneFromDisk(const QString& path) {
    if (QFileInfo(path).isDir()) return false;
    const QDir parent(QFileInfo(path).path());
    return parent.exists() && !parent.isEmpty(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot);
}

QString now() { return QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")); }
}  // namespace

FoldersDialog::FoldersDialog(const QString& catalog, QWidget* parent) : QDialog(parent), catalog_(catalog) {
    resize(760, 420);
    note_ = new QLabel;
    note_->setWordWrap(true);
    table_ = new QTableWidget(0, 4);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->verticalHeader()->hide();
    table_->horizontalHeader()->setStretchLastSection(false);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    addButton_ = new QPushButton;
    removeButton_ = new QPushButton;
    restoreButton_ = new QPushButton;
    deleteButton_ = new QPushButton;
    purgeButton_ = new QPushButton;
    closeButton_ = new QPushButton;
    closeButton_->setDefault(true);

    auto* buttons = new QHBoxLayout;
    buttons->addWidget(addButton_);
    buttons->addWidget(removeButton_);
    buttons->addWidget(restoreButton_);
    buttons->addWidget(deleteButton_);
    buttons->addWidget(purgeButton_);
    buttons->addStretch(1);
    buttons->addWidget(closeButton_);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(note_);
    layout->addWidget(table_, 1);
    layout->addLayout(buttons);

    connect(table_, &QTableWidget::itemSelectionChanged, this, &FoldersDialog::updateButtons);
    connect(addButton_, &QPushButton::clicked, this, &FoldersDialog::addRequested);
    connect(removeButton_, &QPushButton::clicked, this, &FoldersDialog::removeSelected);
    connect(restoreButton_, &QPushButton::clicked, this, &FoldersDialog::restoreSelected);
    connect(deleteButton_, &QPushButton::clicked, this, &FoldersDialog::deleteSelected);
    connect(purgeButton_, &QPushButton::clicked, this, &FoldersDialog::purge);
    connect(closeButton_, &QPushButton::clicked, this, &QDialog::accept);
    retranslate();
    reload();
}

int FoldersDialog::rowCount() const { return table_->rowCount(); }

void FoldersDialog::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && note_) {
        retranslate();
        reload();
    }
    QDialog::changeEvent(event);
}

void FoldersDialog::retranslate() {
    setWindowTitle(tr("Watched folders"));
    note_->setText(tr("The folders this catalog reads. Stopping to watch a folder takes its photos out of the analyses; "
                      "the catalog keeps them and the folder can be watched again, "
                      "until you delete its data. Nothing is ever erased from the disk."));
    table_->setHorizontalHeaderLabels({tr("Folder"), tr("Photos"), tr("Last pass"), tr("State")});
    addButton_->setText(tr("Add folders..."));
    removeButton_->setText(tr("Stop watching"));
    restoreButton_->setText(tr("Watch again"));
    deleteButton_->setText(tr("Delete data..."));
    purgeButton_->setText(tr("Purge..."));
    closeButton_->setText(tr("Close"));
}

void FoldersDialog::reload() {
    table_->setRowCount(0);
    std::string error;
    auto db = Database::open(catalog_.toStdString(), Database::Mode::ReadOnly, &error);
    if (db) {
        Catalog catalog(*db);
        const QLocale locale;
        for (const FolderInfo& f : catalog.allFolders()) {
            const int row = table_->rowCount();
            table_->insertRow(row);
            const bool removed = !f.removedAt.empty();
            auto* path = new QTableWidgetItem(shownPath(f.path));
            path->setData(kIdRole, f.id);
            path->setData(kRemovedRole, removed);
            path->setData(kMissingRole, goneFromDisk(QString::fromStdString(f.path)));
            auto* photos = new QTableWidgetItem(locale.toString(static_cast<qlonglong>(f.photos)));
            photos->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            const QString scan = f.lastScanAt.empty() ? tr("never") : QString::fromStdString(f.lastScanAt);
            auto* state = new QTableWidgetItem(removed ? tr("Not watched") : tr("Watched"));
            table_->setItem(row, 0, path);
            table_->setItem(row, 1, photos);
            table_->setItem(row, 2, new QTableWidgetItem(scan));
            table_->setItem(row, 3, state);
            if (removed) {
                for (int c = 0; c < 4; ++c) table_->item(row, c)->setForeground(palette().color(QPalette::Disabled, QPalette::Text));
            }
        }
    }
    updateButtons();
}

void FoldersDialog::updateButtons() {
    const int row = table_->currentRow();
    const bool selected = row >= 0 && table_->item(row, 0);
    const bool removed = selected && table_->item(row, 0)->data(kRemovedRole).toBool();
    removeButton_->setEnabled(selected && !removed);
    restoreButton_->setEnabled(selected && removed);
    deleteButton_->setEnabled(selected);
    bool purgeable = false;
    for (int r = 0; r < table_->rowCount(); ++r)
        purgeable = purgeable || table_->item(r, 0)->data(kRemovedRole).toBool() || table_->item(r, 0)->data(kMissingRole).toBool();
    purgeButton_->setEnabled(purgeable);
}

void FoldersDialog::removeSelected() {
    const int row = table_->currentRow();
    if (row < 0) return;
    const QString path = table_->item(row, 0)->text();
    const auto answer = QMessageBox::question(this, windowTitle(),
                                              tr("Stop watching %1?\n\nIts photos leave the analyses. Nothing is deleted: the folder can be watched again.").arg(path));
    if (answer != QMessageBox::Yes) return;
    std::string error;
    auto db = Database::open(catalog_.toStdString(), Database::Mode::ReadWrite, &error);
    if (!db) {
        QMessageBox::warning(this, windowTitle(), QString::fromStdString(error));
        return;
    }
    Catalog catalog(*db);
    if (!catalog.removeFolder(table_->item(row, 0)->data(kIdRole).toInt(), now().toStdString())) {
        QMessageBox::warning(this, windowTitle(), QString::fromStdString(catalog.error()));
        return;
    }
    reload();
    emit changed();
}

void FoldersDialog::restoreSelected() {
    const int row = table_->currentRow();
    if (row < 0) return;
    std::string error;
    auto db = Database::open(catalog_.toStdString(), Database::Mode::ReadWrite, &error);
    if (!db) {
        QMessageBox::warning(this, windowTitle(), QString::fromStdString(error));
        return;
    }
    Catalog catalog(*db);
    catalog.restoreFolder(table_->item(row, 0)->data(kIdRole).toInt());
    reload();
    emit changed();
    QMessageBox::information(this, windowTitle(), tr("The folder is watched again. Its photos come back at the next indexing pass."));
}

void FoldersDialog::deleteSelected() {
    const int row = table_->currentRow();
    if (row < 0) return;
    const QString path = table_->item(row, 0)->text();
    // "No" is the default, here and below: a key pressed too fast must not erase.
    if (QMessageBox::warning(this, windowTitle(),
                             tr("Delete the data of %1 from the catalog?\n\nThis cannot be undone: only indexing the folder again brings it "
                                "back. The photos on the disk are not touched.").arg(path),
                             QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
    erase({table_->item(row, 0)->data(kIdRole).toInt()}, false);
}

// The removed folders all at once, then the watched folders gone from the disk, one question each. Nothing is erased
// before the last answer, so Cancel leaves everything.
void FoldersDialog::purge() {
    bool anyRemoved = false;
    std::vector<int> gone;
    std::vector<QString> paths;
    for (int r = 0; r < table_->rowCount(); ++r) {
        const QTableWidgetItem* item = table_->item(r, 0);
        if (item->data(kRemovedRole).toBool()) {
            anyRemoved = true;
        } else if (item->data(kMissingRole).toBool()) {
            gone.push_back(item->data(kIdRole).toInt());
            paths.push_back(item->text());
        }
    }
    const bool removed = anyRemoved && QMessageBox::warning(this, windowTitle(),
        tr("Delete from the catalog the data of every folder that is not watched?\n\nThis cannot be undone: only indexing "
           "these folders again brings them back. The photos on the disk are not touched."),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
    std::vector<int> confirmed;
    for (std::size_t i = 0; i < gone.size(); ++i) {
        const auto answer = QMessageBox::warning(this, windowTitle(),
            tr("%1 is not found on the disk.\n\nIf it is on a USB key, an external drive or a network share that is not connected, answer No.\n\n"
               "Delete its data from the catalog? This cannot be undone.").arg(paths[i]),
            QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel, QMessageBox::No);
        if (answer == QMessageBox::Cancel) return;
        if (answer == QMessageBox::Yes) confirmed.push_back(gone[i]);
    }
    if (removed || !confirmed.empty()) erase(confirmed, removed);
}

void FoldersDialog::erase(const std::vector<int>& folderIds, bool removedToo) {
    std::string error;
    auto db = Database::open(catalog_.toStdString(), Database::Mode::ReadWrite, &error);
    if (!db) {
        QMessageBox::warning(this, windowTitle(), QString::fromStdString(error));
        return;
    }
    Catalog catalog(*db);
    bool ok = !removedToo || catalog.purgeRemovedFolders();
    for (std::size_t i = 0; ok && i < folderIds.size(); ++i) ok = catalog.deleteFolder(folderIds[i]);
    if (!ok) QMessageBox::warning(this, windowTitle(), QString::fromStdString(catalog.error()));
    reload();  // even after a failure: what was erased before it is gone
    emit changed();
}

}  // namespace sillage::app

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "FoldersDialog.h"

#include <QDateTime>
#include <QDir>
#include <QEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "sillage/catalog.h"
#include "sillage/database.h"

namespace sillage::app {

namespace {
constexpr int kIdRole = Qt::UserRole + 1;
constexpr int kRemovedRole = Qt::UserRole + 2;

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
    closeButton_ = new QPushButton;
    closeButton_->setDefault(true);

    auto* buttons = new QHBoxLayout;
    buttons->addWidget(addButton_);
    buttons->addWidget(removeButton_);
    buttons->addWidget(restoreButton_);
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
                      "nothing is erased from the catalog or from the disk, and the folder can be watched again."));
    table_->setHorizontalHeaderLabels({tr("Folder"), tr("Photos"), tr("Last pass"), tr("State")});
    addButton_->setText(tr("Add folders..."));
    removeButton_->setText(tr("Stop watching"));
    restoreButton_->setText(tr("Watch again"));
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
            auto* path = new QTableWidgetItem(QDir::toNativeSeparators(QString::fromStdString(f.path)));
            path->setData(kIdRole, f.id);
            path->setData(kRemovedRole, removed);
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

}  // namespace sillage::app

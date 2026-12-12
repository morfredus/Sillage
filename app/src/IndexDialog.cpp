// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "IndexDialog.h"

#include <QCheckBox>
#include <QDir>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontMetrics>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QProgressBar>
#include <QPushButton>
#include <QSettings>
#include <QThread>
#include <QVBoxLayout>

#include <algorithm>

#include "FolderPicker.h"
#include "sillage/catalog.h"
#include "sillage/database.h"
#include "sillage/exiftool_session.h"

namespace sillage::app {

namespace {
constexpr int kPendingRole = Qt::UserRole + 1;  // a folder the person added, not yet in the catalog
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

    const QStringList chosen = settings.value(QStringLiteral("indexProviders"), QStringList{QStringLiteral("darktable"), QStringLiteral("xmp"),
                                                                                            QStringLiteral("dxo"), QStringLiteral("lightcraft"), QStringLiteral("rawtherapee")}).toStringList();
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
    full_ = new QCheckBox;
    exiftool_ = new QLineEdit(settings.value(QStringLiteral("exiftool"), QStringLiteral("exiftool")).toString());
    exiftoolButton_ = new QPushButton;
    exiftoolState_ = new QLabel;
    bar_ = new QProgressBar;
    bar_->setRange(0, 100);
    bar_->setValue(0);
    folderBar_ = new QProgressBar;
    folderBar_->setRange(0, 100);
    folderBar_->setValue(0);
    folderBar_->setFormat(QStringLiteral("%v / %m"));
    counter_ = new QLabel;
    current_ = new QLabel;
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
    for (QCheckBox* b : {darktable_, xmp_, dxo_, lightcraft_, rawtherapee_}) providerRow->addWidget(b);
    providerRow->addStretch(1);
    grid->addWidget(providersLabel_, 3, 0);
    grid->addLayout(providerRow, 3, 1, 1, 2);
    grid->addWidget(full_, 4, 1, 1, 2);
    grid->addWidget(exiftoolLabel_, 5, 0);
    grid->addWidget(exiftool_, 5, 1);
    grid->addWidget(exiftoolButton_, 5, 2);
    grid->addWidget(exiftoolState_, 6, 1, 1, 2);
    grid->setColumnStretch(1, 1);

    auto* buttons = new QHBoxLayout;
    buttons->addStretch(1);
    buttons->addWidget(startButton_);
    buttons->addWidget(closeButton_);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(grid);
    layout->addWidget(counter_);
    layout->addWidget(bar_);
    layout->addWidget(current_);
    layout->addWidget(folderBar_);
    layout->addWidget(result_);
    layout->addLayout(buttons);

    connect(catalogButton_, &QPushButton::clicked, this, &IndexDialog::chooseCatalog);
    connect(catalog_, &QLineEdit::editingFinished, this, &IndexDialog::refreshWatched);
    connect(addButton_, &QPushButton::clicked, this, &IndexDialog::addFolder);
    connect(removeButton_, &QPushButton::clicked, this, &IndexDialog::removeFolder);
    connect(folders_, &QListWidget::currentRowChanged, this, [this] {
        const QListWidgetItem* item = folders_->currentItem();
        removeButton_->setEnabled(!running_ && item && item->data(kPendingRole).toBool());
    });
    connect(exiftoolButton_, &QPushButton::clicked, this, &IndexDialog::chooseExiftool);
    connect(exiftool_, &QLineEdit::editingFinished, this, &IndexDialog::refreshExiftool);
    connect(startButton_, &QPushButton::clicked, this, [this] {
        if (running_) {
            // Stop: the pass ends after the file in hand, with what was read so far saved.
            if (job_) job_->cancel();
            startButton_->setEnabled(false);
        } else {
            start();
        }
    });
    connect(closeButton_, &QPushButton::clicked, this, &QDialog::reject);

    retranslate();
    refreshWatched();
    refreshExiftool();
    resize(640, 520);
}

IndexDialog::~IndexDialog() {
    // Closed in the middle of a pass: stop it and wait, so nothing writes to the catalog after the window is gone.
    if (thread_) {
        if (job_) job_->cancel();
        thread_->quit();
        thread_->wait();
        delete job_;
    }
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
    full_->setText(tr("Read every photo again (slower)"));
    exiftoolLabel_->setText(tr("ExifTool:"));
    exiftoolButton_->setText(tr("Choose..."));
    startButton_->setText(running_ ? tr("Stop") : tr("Start"));
    closeButton_->setText(tr("Close"));
    refreshExiftool();
}

void IndexDialog::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && startButton_) retranslate();
    QDialog::changeEvent(event);
}

void IndexDialog::reject() {
    // A pass is under way: ask it to stop and close once it has, so the catalog is never left in the middle of a write.
    if (running_) {
        closeWhenDone_ = true;
        if (job_) job_->cancel();
        startButton_->setEnabled(false);
        closeButton_->setEnabled(false);
        return;
    }
    QDialog::reject();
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
        for (int i = 0; i < folders_->count(); ++i) known = known || QDir::cleanPath(QDir::fromNativeSeparators(folders_->item(i)->text())) == QDir::cleanPath(dir);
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
                auto* item = new QListWidgetItem(QDir::toNativeSeparators(folder));
                item->setData(kPendingRole, false);
                folders_->addItem(item);
                pending.removeAll(QDir::toNativeSeparators(folder));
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
    std::string detail;
    const QString binary = exiftool_->text().trimmed().isEmpty() ? QStringLiteral("exiftool") : exiftool_->text().trimmed();
    if (ExifToolSession::probe(binary.toStdString(), &detail)) {
        exiftoolState_->setText(tr("%1 found.").arg(QString::fromStdString(detail)));
    } else {
        exiftoolState_->setText(tr("ExifTool not found: choose the program above, or install it (exiftool.org)."));
    }
}

QStringList IndexDialog::providers() const {
    QStringList list;
    if (darktable_->isChecked()) list << QStringLiteral("darktable");
    if (xmp_->isChecked()) list << QStringLiteral("xmp");
    if (dxo_->isChecked()) list << QStringLiteral("dxo");
    if (lightcraft_->isChecked()) list << QStringLiteral("lightcraft");
    if (rawtherapee_->isChecked()) list << QStringLiteral("rawtherapee");
    return list;
}

QStringList IndexDialog::pendingFolders() const {
    QStringList list;
    for (int i = 0; i < folders_->count(); ++i) {
        if (folders_->item(i)->data(kPendingRole).toBool()) list << folders_->item(i)->text();
    }
    return list;
}

void IndexDialog::setRunning(bool running) {
    running_ = running;
    for (QWidget* w : {static_cast<QWidget*>(catalog_), static_cast<QWidget*>(catalogButton_), static_cast<QWidget*>(addButton_),
                       static_cast<QWidget*>(removeButton_), static_cast<QWidget*>(folders_), static_cast<QWidget*>(darktable_),
                       static_cast<QWidget*>(xmp_), static_cast<QWidget*>(dxo_), static_cast<QWidget*>(lightcraft_),
                       static_cast<QWidget*>(rawtherapee_), static_cast<QWidget*>(full_), static_cast<QWidget*>(exiftool_), static_cast<QWidget*>(exiftoolButton_)}) {
        w->setEnabled(!running);
    }
    startButton_->setText(running ? tr("Stop") : tr("Start"));
    startButton_->setEnabled(true);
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
    IndexRequest request;
    request.catalog = catalog;
    for (const QString& folder : pendingFolders()) request.folders << QDir::cleanPath(folder);
    request.providers = providers();
    request.full = full_->isChecked();
    const QString binary = exiftool_->text().trimmed();
    request.exiftool = binary == QStringLiteral("exiftool") ? QString() : binary;

    QSettings settings;
    settings.setValue(QStringLiteral("indexProviders"), request.providers);
    settings.setValue(QStringLiteral("exiftool"), binary);

    result_->clear();
    counter_->setText(tr("Starting..."));
    current_->clear();
    bar_->setRange(0, 0);  // busy until the counting is over
    folderBar_->setRange(0, 0);
    closeWhenDone_ = false;
    setRunning(true);

    job_ = new IndexJob(request);
    thread_ = new QThread(this);
    job_->moveToThread(thread_);
    connect(thread_, &QThread::started, job_, &IndexJob::run);
    connect(job_, &IndexJob::progress, this, &IndexDialog::onProgress);
    connect(job_, &IndexJob::finished, this, &IndexDialog::onFinished);
    // Direct, not queued: the thread must stop from its own side, because onFinished (queued to this thread) waits for it.
    connect(job_, &IndexJob::finished, thread_, &QThread::quit, Qt::DirectConnection);
    thread_->start();
}

void IndexDialog::onProgress(const IndexProgressInfo& info) {
    const QLocale locale;
    const QFontMetrics metrics(current_->font());
    const int room = std::max(200, width() - 40);
    if (info.counting) {
        // Every folder is listed first, so that the bar of the whole pass has an exact total from the first photo on.
        bar_->setRange(0, 0);
        folderBar_->setRange(0, 0);
        counter_->setText(tr("Counting the photos... %1 of %2 folders listed").arg(info.foldersDone).arg(info.foldersTotal));
        current_->setText(metrics.elidedText(QDir::toNativeSeparators(info.folder), Qt::ElideMiddle, room));
        return;
    }
    if (info.total > 0) {
        bar_->setRange(0, 100);
        bar_->setValue(static_cast<int>(std::min<qint64>(100, info.seen * 100 / info.total)));
        counter_->setText(tr("%1 / %2 photos processed").arg(locale.toString(info.seen), locale.toString(info.total)));
    } else {
        bar_->setRange(0, 100);
        bar_->setValue(0);
        counter_->setText(tr("%1 photos processed").arg(locale.toString(info.seen)));
    }
    // The folder in hand has its own bar, back to zero at each folder.
    folderBar_->setRange(0, static_cast<int>(std::max<qint64>(1, info.folderTotal)));
    folderBar_->setValue(static_cast<int>(std::min(info.folderSeen, std::max<qint64>(1, info.folderTotal))));
    current_->setText(metrics.elidedText(tr("Folder %1 of %2: %3").arg(std::min(info.foldersDone + 1, info.foldersTotal)).arg(info.foldersTotal)
                                             .arg(QDir::toNativeSeparators(info.folder)), Qt::ElideMiddle, room));
}

void IndexDialog::onFinished(const IndexSummary& s) {
    // The worker has returned from its slot: wait for its loop to end, then both objects can go.
    thread_->wait();
    delete job_;
    delete thread_;
    job_ = nullptr;
    thread_ = nullptr;
    setRunning(false);
    closeButton_->setEnabled(true);
    bar_->setRange(0, 100);
    folderBar_->setRange(0, 100);
    const QLocale locale;
    if (s.state == QLatin1String("failed")) {
        bar_->setValue(0);
        folderBar_->setValue(0);
        result_->setText(tr("The indexing could not start: %1").arg(s.error));
        return;
    }
    bar_->setValue(s.state == QLatin1String("done") ? 100 : bar_->value());
    folderBar_->setValue(s.state == QLatin1String("done") ? 100 : folderBar_->value());
    QString text = s.cancelled ? tr("Stopped. ") : (s.state == QLatin1String("done") ? QString() : tr("Interrupted: a source became unavailable. "));
    text += tr("%1 photos seen, %2 new, %3 updated, %4 gone, %5 errors.")
                .arg(locale.toString(s.seen), locale.toString(s.created), locale.toString(s.updated), locale.toString(s.missing), locale.toString(s.errors));
    result_->setText(text);
    refreshWatched();
    if (s.seen > 0) emit indexed(QDir::cleanPath(catalog_->text().trimmed()));
    if (closeWhenDone_) QDialog::reject();
}

}  // namespace sillage::app

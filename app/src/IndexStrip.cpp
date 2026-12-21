// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "IndexStrip.h"

#include <QDir>
#include <QEvent>
#include <QFontMetrics>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QProgressBar>
#include <QPushButton>
#include <QThread>
#include <QVBoxLayout>

#include <algorithm>

namespace sillage::app {

IndexStrip::IndexStrip(QWidget* parent) : QFrame(parent) {
    setFrameShape(QFrame::StyledPanel);
    updateButton_ = new QPushButton;
    reindexButton_ = new QPushButton;
    stopButton_ = new QPushButton;
    stopButton_->hide();
    status_ = new QLabel;
    // A long result or folder name must not widen the window: the labels take what room there is.
    status_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);

    bar_ = new QProgressBar;
    bar_->setRange(0, 100);
    folderBar_ = new QProgressBar;
    folderBar_->setRange(0, 100);
    folderBar_->setFormat(QStringLiteral("%v / %m"));
    counter_ = new QLabel;
    current_ = new QLabel;
    current_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    current_->setMinimumWidth(120);

    details_ = new QWidget;
    auto* grid = new QGridLayout(details_);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->addWidget(counter_, 0, 0);
    grid->addWidget(bar_, 0, 1);
    grid->addWidget(current_, 1, 0);
    grid->addWidget(folderBar_, 1, 1);
    grid->setColumnStretch(0, 1);
    grid->setColumnStretch(1, 2);
    details_->hide();

    auto* row = new QHBoxLayout;
    row->addWidget(updateButton_);
    row->addWidget(reindexButton_);
    row->addWidget(status_, 1);
    row->addWidget(stopButton_);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 4, 8, 4);
    layout->addLayout(row);
    layout->addWidget(details_);

    connect(updateButton_, &QPushButton::clicked, this, &IndexStrip::updateRequested);
    connect(reindexButton_, &QPushButton::clicked, this, &IndexStrip::reindexRequested);
    connect(stopButton_, &QPushButton::clicked, this, [this] {
        // The pass ends after the file in hand, with what was read so far saved.
        if (job_) job_->cancel();
        stopButton_->setEnabled(false);
    });
    retranslate();
}

IndexStrip::~IndexStrip() { cancelAndWait(); }

void IndexStrip::retranslate() {
    updateButton_->setText(tr("Update the index"));
    updateButton_->setToolTip(tr("Read only the photos that are new or changed in the watched folders."));
    reindexButton_->setText(tr("Reindex everything"));
    reindexButton_->setToolTip(tr("Read every photo of the watched folders again (slower)."));
    stopButton_->setText(tr("Stop"));
    if (running()) {
        status_->setText(tr("Indexing in progress..."));
    } else {
        status_->setText(lastResult_.isEmpty() ? tr("No indexing in progress.") : lastResult_);
    }
}

void IndexStrip::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && status_) retranslate();
    QFrame::changeEvent(event);
}

void IndexStrip::setRunning(bool running) {
    updateButton_->setEnabled(!running);
    reindexButton_->setEnabled(!running);
    stopButton_->setVisible(running);
    stopButton_->setEnabled(true);
    details_->setVisible(running);
    emit runningChanged(running);
}

void IndexStrip::start(const IndexRequest& request) {
    if (running()) return;
    clock_.start();
    samples_.clear();
    sidecarPhase_ = false;
    catalog_ = QDir::cleanPath(request.catalog);
    lastResult_.clear();
    counter_->setText(tr("Starting..."));
    current_->clear();
    bar_->setRange(0, 0);  // busy until the counting is over
    folderBar_->setRange(0, 0);

    job_ = new IndexJob(request);
    thread_ = new QThread(this);
    job_->moveToThread(thread_);
    connect(thread_, &QThread::started, job_, &IndexJob::run);
    connect(job_, &IndexJob::progress, this, &IndexStrip::onProgress);
    connect(job_, &IndexJob::finished, this, &IndexStrip::onFinished);
    // Direct, not queued: the thread must stop from its own side, because onFinished (queued to this thread) waits for it.
    connect(job_, &IndexJob::finished, thread_, &QThread::quit, Qt::DirectConnection);
    setRunning(true);
    retranslate();
    thread_->start();
}

void IndexStrip::cancelAndWait() {
    // Closed in the middle of a pass: stop it and wait, so nothing writes to the catalog after the window is gone.
    if (!thread_) return;
    if (job_) job_->cancel();
    thread_->quit();
    thread_->wait();
    delete job_;
    delete thread_;
    job_ = nullptr;
    thread_ = nullptr;
}

QString IndexStrip::remainingText(qint64 seconds) {
    if (seconds < 60) return tr("less than a minute");
    const qint64 minutes = (seconds + 30) / 60;
    if (minutes < 60) return tr("about %1 min").arg(minutes);
    return tr("about %1 h %2 min").arg(minutes / 60).arg(minutes % 60, 2, 10, QLatin1Char('0'));
}

QString IndexStrip::timeLeft(qint64 done, qint64 total) {
    // The pace of the last minute, not of the whole pass: a folder already read goes by fast and one to read goes slowly.
    if (!clock_.isValid() || total <= done) return {};
    const qint64 now = clock_.elapsed();
    samples_.append({now, done});
    while (samples_.size() > 2 && now - samples_.front().first > 60000) samples_.removeFirst();
    const qint64 span = now - samples_.front().first, moved = done - samples_.front().second;
    if (span < 5000 || moved <= 0) return {};   // too early to say anything
    return remainingText((total - done) * span / moved / 1000);
}

void IndexStrip::onProgress(const IndexProgressInfo& info) {
    // Also the way to show a pass in progress without a job (the help picture).
    details_->show();
    status_->setText(tr("Indexing in progress..."));
    const QLocale locale;
    const QFontMetrics metrics(current_->font());
    const int room = std::max(150, current_->width());
    if (info.counting) {
        // Every folder is listed first, so that the bar of the whole pass has an exact total from the first photo on.
        bar_->setRange(0, 0);
        folderBar_->setRange(0, 0);
        counter_->setText(tr("Counting the photos... %1 of %2 folders listed").arg(info.foldersDone).arg(info.foldersTotal));
        current_->setText(metrics.elidedText(QDir::toNativeSeparators(info.folder), Qt::ElideMiddle, room));
        return;
    }
    if (info.library) {
        // The photos are all read; the sidecars are matched now, which takes a while on a big library.
        if (!sidecarPhase_) {
            sidecarPhase_ = true;
            samples_.clear();
        }
        bar_->setRange(0, static_cast<int>(std::max<qint64>(1, info.libraryTotal)));
        bar_->setValue(static_cast<int>(std::min(info.libraryDone, std::max<qint64>(1, info.libraryTotal))));
        counter_->setText(tr("Reading the sidecars... %1 / %2 photos").arg(locale.toString(info.libraryDone), locale.toString(info.libraryTotal)));
        if (const QString left = timeLeft(info.libraryDone, info.libraryTotal); !left.isEmpty()) counter_->setText(tr("%1 (%2 left)").arg(counter_->text(), left));
        return;
    }
    bar_->setRange(0, 100);
    if (info.total > 0) {
        bar_->setValue(static_cast<int>(std::min<qint64>(100, info.seen * 100 / info.total)));
        counter_->setText(tr("%1 / %2 photos processed").arg(locale.toString(info.seen), locale.toString(info.total)));
        if (const QString left = timeLeft(info.seen, info.total); !left.isEmpty()) counter_->setText(tr("%1 (%2 left)").arg(counter_->text(), left));
    } else {
        bar_->setValue(0);
        counter_->setText(tr("%1 photos processed").arg(locale.toString(info.seen)));
    }
    // The folder in hand has its own bar, back to zero at each folder.
    folderBar_->setRange(0, static_cast<int>(std::max<qint64>(1, info.folderTotal)));
    folderBar_->setValue(static_cast<int>(std::min(info.folderSeen, std::max<qint64>(1, info.folderTotal))));
    current_->setText(metrics.elidedText(tr("Folder %1 of %2: %3").arg(std::min(info.foldersDone + 1, info.foldersTotal)).arg(info.foldersTotal)
                                             .arg(QDir::toNativeSeparators(info.folder)), Qt::ElideMiddle, room));
}

void IndexStrip::onFinished(const IndexSummary& s) {
    // The worker has returned from its slot: wait for its loop to end, then both objects can go.
    cancelAndWait();
    const QLocale locale;
    if (s.state == QLatin1String("failed")) {
        lastResult_ = tr("The indexing could not start: %1").arg(s.error);
    } else {
        if (s.cancelled) lastResult_ = tr("Stopped. ");
        else if (s.state == QLatin1String("incomplete")) lastResult_ = tr("Incomplete: %1 writes to the catalog failed (disk full, or the catalog is locked by another program). ").arg(locale.toString(s.writeFailures));
        else if (s.state != QLatin1String("done")) lastResult_ = tr("Interrupted: a source became unavailable. ");
        else lastResult_.clear();
        lastResult_ += tr("%1 photos seen, %2 new, %3 updated, %4 gone, %5 errors.")
                           .arg(locale.toString(s.seen), locale.toString(s.created), locale.toString(s.updated), locale.toString(s.missing), locale.toString(s.errors));
        if (!s.warnings.isEmpty()) lastResult_ += QLatin1Char(' ') + tr("Libraries: %1").arg(s.warnings.join(QStringLiteral("; ")));
    }
    setRunning(false);
    retranslate();
    if (s.state != QLatin1String("failed") && s.seen > 0) emit indexed(catalog_);
}

}  // namespace sillage::app

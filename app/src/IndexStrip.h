// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
//
// The band at the bottom of the main window: the two ways to run an indexing pass and, whatever tab is shown, what the
// pass in progress is doing (the whole pass and the folder in hand). It owns the worker thread of the pass; the
// reading itself belongs to the engine.
#pragma once

#include <QElapsedTimer>
#include <QFrame>
#include <QVector>

#include "IndexJob.h"

class QLabel;
class QProgressBar;
class QPushButton;
class QThread;

namespace sillage::app {

class IndexStrip : public QFrame {
    Q_OBJECT
public:
    explicit IndexStrip(QWidget* parent = nullptr);
    ~IndexStrip() override;

    bool running() const { return job_ != nullptr; }
    // Starts a pass; nothing happens while one is running (the buttons are off then).
    void start(const IndexRequest& request);
    // Asks the pass to stop after the file in hand and returns once its thread is gone, so nothing writes to the
    // catalog afterwards.
    void cancelAndWait();
    // Shows one progress report. The thread of the pass sends them here; the help picture of a pass in progress too.
    void onProgress(const IndexProgressInfo& info);
    // "about 12 min" for a time left, in the language of the window.
    static QString remainingText(qint64 seconds);

signals:
    void updateRequested();    // the "update" button: read what changed in the watched folders
    void reindexRequested();   // the "reindex" button: read every photo of the watched folders again
    void runningChanged(bool running);
    // The pass ended with something written: the catalog is worth loading again.
    void indexed(const QString& catalog);

protected:
    void changeEvent(QEvent* event) override;

private:
    void retranslate();
    void onFinished(const IndexSummary& summary);
    void setRunning(bool running);
    // The time left for `total - done` items, from the pace of the last minute; empty until the pace is known.
    QString timeLeft(qint64 done, qint64 total);

    QPushButton* updateButton_ = nullptr;
    QPushButton* reindexButton_ = nullptr;
    QPushButton* stopButton_ = nullptr;
    QLabel* status_ = nullptr;
    QWidget* details_ = nullptr;
    QLabel* counter_ = nullptr;
    QLabel* current_ = nullptr;
    QProgressBar* bar_ = nullptr;        // the whole pass
    QProgressBar* folderBar_ = nullptr;  // the folder in hand

    QString catalog_;   // the catalog the pass in progress writes to
    QString lastResult_;  // how the last pass ended, shown while idle
    QElapsedTimer clock_;                         // since the pass started
    bool sidecarPhase_ = false;                   // the sidecars are being read: another count, so another pace
    QVector<QPair<qint64, qint64>> samples_;      // (ms, items done) over the last minute: the pace
    QThread* thread_ = nullptr;
    IndexJob* job_ = nullptr;
};

}  // namespace sillage::app

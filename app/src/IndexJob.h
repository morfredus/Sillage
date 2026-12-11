// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
//
// One indexing pass run for the application: it opens the catalog, adds the folders, runs the engine's pass and
// reports. It has no window, so a test can drive it, and it is meant to live in a worker thread: `run` blocks until
// the pass ends, `cancel` may be called from any thread.
#pragma once

#include <QMetaType>
#include <QObject>
#include <QString>
#include <QStringList>
#include <atomic>

namespace sillage::app {

struct IndexRequest {
    QString catalog;       // the SQLite file; created when missing
    QStringList folders;   // folders to watch; each is also an allowed root
    QStringList providers; // sidecar providers, best first; empty switches the library off
    bool full = false;     // read every photo again, not only what changed
    QString exiftool;      // empty: "exiftool" from the PATH
};

struct IndexSummary {
    QString state;  // "done", "interrupted" or "failed"
    QString error;  // why it failed to start
    int seen = 0, created = 0, updated = 0, missing = 0, unavailable = 0, errors = 0;
    bool cancelled = false;  // the person stopped it (state is then "interrupted")
};

class IndexJob : public QObject {
    Q_OBJECT
public:
    explicit IndexJob(IndexRequest request, QObject* parent = nullptr);
    void cancel() { cancelled_ = true; }

public slots:
    void run();

signals:
    // `total` is an estimate (the last pass's count) until `totalFinal`; -1 when nothing is known yet.
    void progress(qint64 seen, qint64 total, bool totalFinal, const QString& folder);
    void finished(const sillage::app::IndexSummary& summary);

private:
    IndexRequest request_;
    std::atomic<bool> cancelled_{false};
};

}  // namespace sillage::app

Q_DECLARE_METATYPE(sillage::app::IndexSummary)

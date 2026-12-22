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
#include <functional>

namespace sillage::app {

struct IndexRequest {
    QString catalog;       // the SQLite file; created when missing
    QStringList folders;   // folders to watch; each is also an allowed root
    QStringList providers; // sidecar providers, best first; empty switches the library off
    QString preferredSidecar;  // when two sidecars disagree: empty = the most recently written wins, else the provider id that wins
    // The libraries other programs keep in their own base, read only, as more sources of the library; empty: not used. The
    // roots are "FROM=TO" lines: where a folder of that base is on this machine when it is not found by itself.
    QString digikamBase, darktableBase, lightroomBase;
    QStringList digikamRoots, darktableRoots, lightroomRoots;
    // `key` is "digikam", "darktable" or "lightroom".
    void setBase(const QString& key, const QString& file, const QStringList& roots) {
        if (key == QLatin1String("digikam")) { digikamBase = file; digikamRoots = roots; }
        else if (key == QLatin1String("darktable")) { darktableBase = file; darktableRoots = roots; }
        else if (key == QLatin1String("lightroom")) { lightroomBase = file; lightroomRoots = roots; }
    }
    bool full = false;     // read every photo again, not only what changed
    QString exiftool;      // empty: the ExifTool shipped next to the program (Windows), else "exiftool" from the PATH
};

// The ExifTool shipped with the Windows packages (exiftool\exiftool.exe next to the program), or empty when there is none.
QString bundledExiftool();

// The ExifTool program as the settings keep it ("exiftool" when nothing was chosen), shared by the settings window and the
// indexing window.
QString exiftoolSetting();
void saveExiftoolSetting(const QString& program);

// Asks whether ExifTool starts: `configured` empty or "exiftool" means the shipped one, else the one on the PATH. It runs in
// another thread (the first start of the shipped program can take several seconds, with Windows checking its files), and
// `done(found, detail)` is called in the window's thread, unless `context` is gone by then.
void probeExiftool(QObject* context, const QString& configured, std::function<void(bool, const QString&)> done);

// What a progress report holds: the whole pass and the folder in hand, each as "seen out of total".
struct IndexProgressInfo {
    bool counting = false;     // every folder is being listed; the totals are not known yet
    qint64 seen = 0;           // photos handled in the whole pass
    qint64 total = -1;         // photos of every folder, exact once the counting is over
    int foldersDone = 0;       // while counting: the folders listed so far; otherwise the folders finished
    int foldersTotal = 0;
    qint64 folderSeen = 0;     // the same for the folder in hand
    qint64 folderTotal = 0;
    QString folder;
    bool library = false;      // the sidecars are being read: no more photos are counted, but the pass is working
    qint64 libraryDone = 0;
    qint64 libraryTotal = 0;
};

struct IndexSummary {
    QString state;  // "done", "interrupted", "incomplete" (writes to the catalog failed) or "failed"
    QString error;  // why it failed to start
    int seen = 0, created = 0, updated = 0, missing = 0, unavailable = 0, errors = 0;
    int writeFailures = 0;  // writes to the catalog that failed (they are in `errors` too)
    bool cancelled = false;  // the person stopped it (state is then "interrupted")
    QStringList warnings;    // what was left out and why (a folder of another program that is not on this computer)
};

class IndexJob : public QObject {
    Q_OBJECT
public:
    explicit IndexJob(IndexRequest request, QObject* parent = nullptr);
    void cancel() { cancelled_ = true; }

public slots:
    void run();

signals:
    void progress(const sillage::app::IndexProgressInfo& info);
    void finished(const sillage::app::IndexSummary& summary);

private:
    IndexRequest request_;
    std::atomic<bool> cancelled_{false};
};

}  // namespace sillage::app

Q_DECLARE_METATYPE(sillage::app::IndexSummary)
Q_DECLARE_METATYPE(sillage::app::IndexProgressInfo)

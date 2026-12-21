// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "IndexJob.h"

#include <algorithm>

#include <QCoreApplication>
#include <QFileInfo>
#include <QPointer>
#include <QSettings>
#include <thread>

#include "sillage/catalog.h"
#include "sillage/database.h"
#include "sillage/exiftool_session.h"
#include "sillage/indexer.h"
#include "PathText.h"

namespace sillage::app {

QString bundledExiftool() {
#ifdef Q_OS_WIN
    const QString path = QCoreApplication::applicationDirPath() + QStringLiteral("/exiftool/exiftool.exe");
    return QFileInfo::exists(path) ? path : QString();
#else
    return {};  // Linux: the .deb depends on the system package
#endif
}


QString exiftoolSetting() {
    const QString program = QSettings().value(QStringLiteral("exiftool"), QStringLiteral("exiftool")).toString().trimmed();
    return program.isEmpty() ? QStringLiteral("exiftool") : program;
}

void saveExiftoolSetting(const QString& program) {
    const QString p = program.trimmed();
    QSettings().setValue(QStringLiteral("exiftool"), p.isEmpty() ? QStringLiteral("exiftool") : p);
}

void probeExiftool(QObject* context, const QString& configured, std::function<void(bool, const QString&)> done) {
    QString binary = configured.trimmed();
    if (binary.isEmpty() || binary == QStringLiteral("exiftool")) binary = bundledExiftool().isEmpty() ? QStringLiteral("exiftool") : bundledExiftool();
    const QPointer<QObject> guard(context);
    // Detached on purpose: a program that never answers leaves this thread stuck, never the window.
    std::thread([binary, guard, done = std::move(done)] {
        std::string detail;
        const bool found = ExifToolSession::probe(binary.toStdString(), &detail);
        const QString text = QString::fromStdString(detail);
        QMetaObject::invokeMethod(QCoreApplication::instance(), [guard, done, found, text] { if (guard) done(found, text); }, Qt::QueuedConnection);
    }).detach();
}

IndexJob::IndexJob(IndexRequest request, QObject* parent) : QObject(parent), request_(std::move(request)) {
    qRegisterMetaType<sillage::app::IndexSummary>();
    qRegisterMetaType<sillage::app::IndexProgressInfo>();
}

void IndexJob::run() {
    IndexSummary summary;
    const auto fail = [&](const QString& why) {
        summary.state = QStringLiteral("failed");
        summary.error = why;
        emit finished(summary);
    };

    std::string error;
    auto db = Database::open(enginePath(request_.catalog), Database::Mode::ReadWrite, &error);
    if (!db || !db->migrate(&error)) return fail(QString::fromStdString(error));
    Catalog catalog(*db);

    IndexOptions options;
    for (const QString& folder : request_.folders) {
        const std::string path = enginePath(folder);
        options.roots.push_back(path);
        if (catalog.addFolder(path, path, std::string(), true, std::string()) == 0) {
            return fail(QStringLiteral("%1: %2").arg(folder, QString::fromStdString(catalog.error())));
        }
    }
    // The folders the catalog already watches stay allowed: the pass covers all of them.
    for (const FolderRow& f : catalog.activeFolders()) {
        if (std::find(options.roots.begin(), options.roots.end(), f.rootPath) == options.roots.end()) options.roots.push_back(f.rootPath);
    }
    for (const QString& provider : request_.providers) options.providers.push_back(provider.toStdString());
    options.preferredSidecar = request_.preferredSidecar.toStdString();
    const auto base = [](const QString& file, const QStringList& lines, std::string& path,
                         std::vector<std::pair<std::string, std::string>>& roots) {
        if (!file.isEmpty()) path = enginePath(file);
        for (const QString& line : lines) {
            const int eq = line.indexOf(QLatin1Char('='));
            if (eq > 0) roots.emplace_back(enginePath(line.left(eq).trimmed()), enginePath(line.mid(eq + 1).trimmed()));
        }
    };
    base(request_.digikamBase, request_.digikamRoots, options.digikamDb, options.digikamRoots);
    base(request_.darktableBase, request_.darktableRoots, options.darktableDb, options.darktableRoots);
    base(request_.lightroomBase, request_.lightroomRoots, options.lightroomCatalog, options.lightroomRoots);
    options.full = request_.full;
    options.trigger = "app";
    const QString exiftool = request_.exiftool.isEmpty() ? bundledExiftool() : request_.exiftool;
    if (!exiftool.isEmpty()) options.exif.binary = exiftool.toStdString();
    options.progress = [this](const IndexProgress& p) {
        IndexProgressInfo info;
        info.counting = p.phase == "counting";
        info.library = p.phase == "library";
        info.libraryDone = p.libraryDone;
        info.libraryTotal = p.libraryTotal;
        info.seen = p.filesSeen;
        info.total = p.filesTotal;
        info.foldersDone = p.foldersDone;
        info.foldersTotal = p.foldersTotal;
        info.folderSeen = p.folderFilesSeen;
        info.folderTotal = p.folderFilesTotal;
        info.folder = QString::fromStdString(p.currentFolder);
        emit progress(info);
    };
    options.cancelled = [this] { return cancelled_.load(); };

    const IndexResult result = runIndex(catalog, options);
    if (!result.error.empty()) return fail(QString::fromStdString(result.error));
    summary.state = QString::fromStdString(result.state);
    summary.seen = result.counts.seen;
    summary.created = result.counts.created;
    summary.updated = result.counts.updated;
    summary.missing = result.counts.missing;
    summary.unavailable = result.counts.unavailable;
    summary.errors = result.counts.errors;
    summary.writeFailures = result.writeFailures;
    summary.cancelled = cancelled_.load();
    for (const std::string& w : result.warnings) summary.warnings << QString::fromStdString(w);
    emit finished(summary);
}

}  // namespace sillage::app

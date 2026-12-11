// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "IndexJob.h"

#include <QDir>
#include <algorithm>

#include "sillage/catalog.h"
#include "sillage/database.h"
#include "sillage/indexer.h"

namespace sillage::app {

namespace {
// The engine compares paths with forward slashes, whatever the system writes.
std::string generic(const QString& path) { return QDir::cleanPath(path).toStdString(); }
}  // namespace

IndexJob::IndexJob(IndexRequest request, QObject* parent) : QObject(parent), request_(std::move(request)) {
    qRegisterMetaType<sillage::app::IndexSummary>();
}

void IndexJob::run() {
    IndexSummary summary;
    const auto fail = [&](const QString& why) {
        summary.state = QStringLiteral("failed");
        summary.error = why;
        emit finished(summary);
    };

    std::string error;
    auto db = Database::open(generic(request_.catalog), Database::Mode::ReadWrite, &error);
    if (!db || !db->migrate(&error)) return fail(QString::fromStdString(error));
    Catalog catalog(*db);

    IndexOptions options;
    for (const QString& folder : request_.folders) {
        const std::string path = generic(folder);
        options.roots.push_back(path);
        catalog.addFolder(path, path, std::string(), true, std::string());
    }
    // The folders the catalog already watches stay allowed: the pass covers all of them.
    for (const FolderRow& f : catalog.activeFolders()) {
        if (std::find(options.roots.begin(), options.roots.end(), f.rootPath) == options.roots.end()) options.roots.push_back(f.rootPath);
    }
    for (const QString& provider : request_.providers) options.providers.push_back(provider.toStdString());
    options.full = request_.full;
    options.trigger = "app";
    if (!request_.exiftool.isEmpty()) options.exif.binary = request_.exiftool.toStdString();
    options.progress = [this](const IndexProgress& p) {
        emit progress(p.filesSeen, p.filesTotal, p.filesTotalFinal, QString::fromStdString(p.currentFolder));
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
    summary.cancelled = cancelled_.load();
    emit finished(summary);
}

}  // namespace sillage::app

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The indexing pass of the application, without a window: tiny JPEG files in a folder, a catalog, ExifTool. It
// reports its progress, ends "done", and a cancelled one ends "interrupted". Skipped (success) without ExifTool.
#include <QCoreApplication>
#include <QDir>
#include <cstdlib>
#include <filesystem>
#include <iostream>

#include "IndexJob.h"
#include "check.h"
#include "testfiles.h"
#include "sillage/exiftool_session.h"

using namespace sillage;
using namespace sillage::app;
using namespace sillage::testing;
namespace fs = std::filesystem;

namespace {
// What a job reported, collected by plain connections (the Qt Test module is not needed for this).
struct Seen {
    int progress = 0, finished = 0;
    qint64 lastSeen = -1;
    IndexSummary summary;
};

void watch(IndexJob& job, Seen& seen) {
    QObject::connect(&job, &IndexJob::progress, [&seen](qint64 count, qint64, bool, const QString&) {
        ++seen.progress;
        seen.lastSeen = count;
    });
    QObject::connect(&job, &IndexJob::finished, [&seen](const IndexSummary& s) {
        ++seen.finished;
        seen.summary = s;
    });
}
}  // namespace

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const char* env = std::getenv("SILLAGE_EXIFTOOL");
    const std::string binary = env && *env ? env : "exiftool";
    std::string detail;
    if (!ExifToolSession::probe(binary, &detail)) {
        std::cout << "SKIP: ExifTool not available (" << detail << ")\n";
        return 0;
    }

    const fs::path root = tempDir("sillage-indexjob-test-");
    fs::create_directories(root / "photos");
    writeFile(root / "photos" / "a.jpg", jpegWith("Cam A", "2024:06:15 14:23:01"));
    writeFile(root / "photos" / "b.jpg", jpegWith("Cam B", "2023:01:02 10:00:00"));
    writeFile(root / "photos" / "c.jpg", jpegWith("Cam C", "2022:12:31 23:59:59"));

    IndexRequest request;
    request.catalog = QString::fromStdString((root / "catalog.db").generic_u8string());
    request.folders = {QString::fromStdString((root / "photos").generic_u8string())};
    request.providers = {QStringLiteral("xmp")};
    request.exiftool = QString::fromStdString(binary);

    {
        IndexJob job(request);
        Seen seen;
        watch(job, seen);
        job.run();   // in this thread: the signals are delivered at once
        CHECK_EQ(seen.finished, 1);
        CHECK(seen.summary.error.isEmpty());
        CHECK(seen.summary.state == QLatin1String("done"));
        CHECK_EQ(seen.summary.seen, 3);
        CHECK_EQ(seen.summary.created, 3);
        CHECK(!seen.summary.cancelled);
        CHECK(seen.progress >= 3);   // the count moves, not only at the end
        CHECK_EQ(seen.lastSeen, 3);
    }
    {
        // The same pass again: nothing changed, so nothing is read again.
        IndexJob job(request);
        Seen seen;
        watch(job, seen);
        job.run();
        CHECK(seen.summary.state == QLatin1String("done") && seen.summary.created == 0 && seen.summary.updated == 0 && seen.summary.seen == 3);
    }
    {
        // Stopped before it starts: nothing is read, and the person's stop is reported.
        writeFile(root / "photos" / "d.jpg", jpegWith("Cam D", "2021:01:01 00:00:00"));
        IndexJob job(request);
        Seen seen;
        watch(job, seen);
        job.cancel();
        job.run();
        CHECK(seen.summary.state == QLatin1String("interrupted") && seen.summary.cancelled && seen.summary.created == 0);
    }
    {
        // A catalog that cannot be created is a failure that says why, not a crash.
        IndexRequest bad = request;
        bad.catalog = QString::fromStdString((root / "no-such-folder" / "catalog.db").generic_u8string());
        IndexJob job(bad);
        Seen seen;
        watch(job, seen);
        job.run();
        CHECK(seen.summary.state == QLatin1String("failed") && !seen.summary.error.isEmpty());
    }
    {
        IndexRequest noTool = request;
        noTool.exiftool = QStringLiteral("sillage-no-such-binary");
        IndexJob job(noTool);
        Seen seen;
        watch(job, seen);
        job.run();
        CHECK(seen.summary.state == QLatin1String("failed") && !seen.summary.error.isEmpty());
    }

    std::error_code ec;
    fs::remove_all(root, ec);
    return TEST_RESULT();
}

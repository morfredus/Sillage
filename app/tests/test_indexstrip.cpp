// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The band of the main window that runs and shows an indexing pass, and the window that only chooses what to index:
// a pass that cannot start ends cleanly and says why, a progress report shows the two bars, and Start hands its
// choices over (Cancel hands nothing).
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QSettings>
#include <QThread>

#include "IndexDialog.h"
#include "IndexStrip.h"
#include "check.h"
#include "testfiles.h"
#include "sillage/exiftool_session.h"

using namespace sillage;
using namespace sillage::app;
using namespace sillage::testing;

namespace {
bool waitUntilIdle(IndexStrip& strip) {
    QElapsedTimer clock;
    clock.start();
    while (strip.running() && clock.elapsed() < 20000) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        QThread::msleep(5);
    }
    return !strip.running();
}

QPushButton* button(QWidget& parent, const QString& text) {
    for (QPushButton* b : parent.findChildren<QPushButton*>()) {
        if (b->text() == text) return b;
    }
    return nullptr;
}

QString statusText(IndexStrip& strip) {
    QString all;
    for (QLabel* l : strip.findChildren<QLabel*>()) all += l->text() + QLatin1Char('\n');
    return all;
}
}  // namespace

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("sillage-test"));
    QCoreApplication::setApplicationName(QStringLiteral("test-indexstrip"));
    QSettings().clear();
    CHECK(IndexStrip::remainingText(20) == QStringLiteral("less than a minute"));
    CHECK(IndexStrip::remainingText(300) == QStringLiteral("about 5 min"));
    CHECK(IndexStrip::remainingText(3900) == QStringLiteral("about 1 h 05 min"));
    const fs::path root = tempDir("sillage-indexstrip-test-");

    // ---- The band, idle: the two buttons are on, nothing is in progress.
    IndexStrip strip;
    strip.show();
    QPushButton* update = button(strip, QStringLiteral("Update the index"));
    QPushButton* reindex = button(strip, QStringLiteral("Reindex everything"));
    QPushButton* stop = button(strip, QStringLiteral("Stop"));
    CHECK(update && reindex && stop);
    CHECK(update->isEnabled() && reindex->isEnabled() && !stop->isVisible());
    CHECK(statusText(strip).contains(QStringLiteral("No indexing in progress.")));
    int clicks = 0;
    QObject::connect(&strip, &IndexStrip::updateRequested, [&] { ++clicks; });
    QObject::connect(&strip, &IndexStrip::reindexRequested, [&] { clicks += 10; });
    update->click();
    reindex->click();
    CHECK_EQ(clicks, 11);

    // ---- A progress report shows the two bars: the whole pass and the folder in hand.
    IndexProgressInfo info;
    info.seen = 2140;
    info.total = 5600;
    info.foldersDone = 1;
    info.foldersTotal = 3;
    info.folderSeen = 840;
    info.folderTotal = 1800;
    info.folder = QStringLiteral("D:\\Photos\\2024");
    strip.onProgress(info);
    const auto bars = strip.findChildren<QProgressBar*>();
    CHECK_EQ(bars.size(), 2);
    CHECK(bars.size() == 2 && bars[0]->isVisibleTo(&strip) && bars[1]->isVisibleTo(&strip));
    CHECK(bars.size() == 2 && bars[0]->value() == 38 && bars[0]->maximum() == 100);
    CHECK(bars.size() == 2 && bars[1]->value() == 840 && bars[1]->maximum() == 1800);
    CHECK(statusText(strip).contains(QStringLiteral("Indexing in progress...")));

    // ---- A pass that cannot start (the "catalog" is a folder) ends, says why, and gives the buttons back.
    int changes = 0;
    bool lastState = false;
    QObject::connect(&strip, &IndexStrip::runningChanged, [&](bool on) {
        ++changes;
        lastState = on;
    });
    IndexRequest bad;
    bad.catalog = QString::fromStdString(root.string());
    bad.providers = {};
    strip.start(bad);
    CHECK(strip.running() && !update->isEnabled() && !reindex->isEnabled());
    CHECK(waitUntilIdle(strip));
    CHECK(update->isEnabled() && reindex->isEnabled() && !stop->isVisible());
    CHECK_EQ(changes, 2);
    CHECK(!lastState);
    CHECK(statusText(strip).contains(QStringLiteral("The indexing could not start")));

    // ---- With ExifTool, a pass over an empty folder ends "done" and reports nothing seen.
    std::string detail;
    if (ExifToolSession::probe("exiftool", &detail)) {
        const fs::path folder = root / "photos";
        fs::create_directories(folder);
        IndexRequest good;
        good.catalog = QString::fromStdString((root / "new.db").string());
        good.folders = {QString::fromStdString(folder.string())};
        good.providers = {};
        bool loaded = false;
        QObject::connect(&strip, &IndexStrip::indexed, [&](const QString&) { loaded = true; });
        strip.start(good);
        CHECK(waitUntilIdle(strip));
        CHECK(statusText(strip).contains(QStringLiteral("0 photos seen")));
        CHECK(!loaded);  // nothing was written: no reason to load the catalog again
    } else {
        std::cout << "SKIP: pass over an empty folder (ExifTool not available)\n";
    }

    // ---- The window that chooses: Start hands the choices over, Cancel hands nothing.
    CHECK_EQ(savedProviders().size(), 6);
    CHECK(savedProviders().contains(QStringLiteral("art")));
    {
        // A list saved before ART existed gets it once; unticking it afterwards sticks; an empty list (library off) stays empty.
        QSettings settings;
        settings.setValue(QStringLiteral("indexProvidersArtOffered"), false);
        settings.setValue(QStringLiteral("indexProviders"), QStringList{QStringLiteral("darktable"), QStringLiteral("xmp")});
        CHECK(savedProviders().contains(QStringLiteral("art")) && savedProviders().size() == 3);
        settings.setValue(QStringLiteral("indexProviders"), QStringList{QStringLiteral("darktable")});
        CHECK(!savedProviders().contains(QStringLiteral("art")));
        settings.setValue(QStringLiteral("indexProvidersArtOffered"), false);
        settings.setValue(QStringLiteral("indexProviders"), QStringList{});
        CHECK(savedProviders().isEmpty());
        settings.remove(QStringLiteral("indexProviders"));
        settings.remove(QStringLiteral("indexProvidersArtOffered"));
    }
    CHECK(savedIndexRequest(QStringLiteral("x.db")).exiftool.isEmpty());
    const fs::path watched = root / "to-index";
    fs::create_directories(watched);
    {
        IndexDialog dialog(QString::fromStdString((root / "choice.db").string()));
        dialog.addFolders({QString::fromStdString(watched.string())});
        dialog.open();
        QPushButton* start = button(dialog, QStringLiteral("Start"));
        CHECK(start && button(dialog, QStringLiteral("Cancel")));
        CHECK(!button(dialog, QStringLiteral("Stop")));
        start->click();
        CHECK_EQ(dialog.result(), static_cast<int>(QDialog::Accepted));
        const IndexRequest chosen = dialog.request();
        CHECK_EQ(chosen.folders.size(), 1);
        CHECK(chosen.catalog.endsWith(QStringLiteral("choice.db")));
        CHECK_EQ(chosen.providers.size(), 6);
        CHECK(!chosen.full);
    }
    {
        IndexDialog dialog(QString::fromStdString((root / "choice.db").string()));
        dialog.open();
        button(dialog, QStringLiteral("Cancel"))->click();
        CHECK_EQ(dialog.result(), static_cast<int>(QDialog::Rejected));
    }
    QSettings().clear();
    std::error_code ignore;
    fs::remove_all(root, ignore);
    return TEST_RESULT();
}

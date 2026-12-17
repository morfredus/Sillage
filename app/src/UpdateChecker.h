// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// New-version check: one plain HTTPS request to GitHub for the releases of the project. Nothing about the person or
// the photos is sent. The comparison and the choice of the release are the engine's (sillage::newerRelease).
#pragma once

#include <QObject>
#include <QUrl>

#include "sillage/updates.h"

class QNetworkAccessManager;
class QWidget;

namespace sillage::app {

// What the person decided in the settings.
struct UpdateSettings {
    bool check = true;        // look once a day (on unless the person switched it off)
    bool prereleases = false; // also tell about beta and rc
    QString lastCheck;        // ISO date of the last answer read
};
UpdateSettings updateSettings();
void saveUpdateSettings(const UpdateSettings& settings);

// True when the daily check is due: switched on, and not yet answered today.
bool updateCheckDue(const UpdateSettings& settings, const QString& today);

// Repository whose releases are read.
inline const char* kReleasesRepo = "morfredus/sillage";

// The file of the new release that replaces this copy of the program, when it can be told which one: opened in the
// browser, never downloaded by the program itself. Empty name: none (the release page is all that is offered).
struct UpdateFile {
    QString name, url;
    qint64 size = 0;
};

// How this copy came to the machine, as the engine's chooseAsset needs it. Separate from the reading of the machine so
// that a test can try every case: `appDir` is the folder of the program, `appImage` whether it runs from an AppImage.
sillage::Platform platformFor(const QString& os, const QString& arch, const QString& appDir, bool appImage);
sillage::Platform currentPlatform();

// Updating an AppImage in place (the `.zsync` of the release, which AppImageUpdate reads: only what changed is fetched). Sillage does not speak
// zsync itself: when the program runs from an AppImage and the tool is on the machine, it can be asked to do it. The tool is the command line of
// AppImageUpdate, `appimageupdatetool` (or the AppImage of it, `appimageupdatetool-x86_64.AppImage`), looked for in the folders given (a test
// gives its own). Empty: none found.
QString findAppImageUpdateTool(const QStringList& dirs);
// The folders it is looked for in: those of the PATH, then the folder of the AppImage itself and the usual places for programs of one's own.
QStringList appImageToolDirs(const QString& appImagePath);
// The file of the AppImage this program runs from (the variable the AppImage runtime sets); empty when it does not run from one.
QString runningAppImage();

struct InPlaceResult {
    bool ok = false;      // the tool ended with success
    bool started = true;  // false: it could not be run, or the person cancelled
    QString output;       // what it said (its two outputs together), the end of it
};
// Runs the tool on the AppImage and waits for it, keeping the window alive. With a `parent`, a window with a Cancel button says it works;
// without (a test), nothing is shown. Gives up after `timeoutMs`. The environment of the AppImage is taken out of the tool's, which is an
// AppImage of its own.
InPlaceResult runAppImageUpdate(QWidget* parent, const QString& tool, const QString& appImage, int timeoutMs = 30 * 60 * 1000);

class UpdateChecker : public QObject {
    Q_OBJECT
public:
    explicit UpdateChecker(QObject* parent = nullptr);
    // A test points it to a server of its own.
    void setEndpoint(const QUrl& url) { endpoint_ = url; }
    void check(bool includePrereleases);

signals:
    // ok: the answer was read. `version` is empty when nothing newer exists. `error` is set when ok is false.
    void finished(bool ok, const QString& version, const QString& url, const QString& notes, const QString& error, const UpdateFile& file);

private:
    QNetworkAccessManager* net_;
    QUrl endpoint_;
};

// Tells what the check found, with the release text. `manual`: also say "up to date", and say errors.
void reportUpdate(QWidget* parent, bool ok, const QString& version, const QString& url, const QString& notes, const QString& error,
                  const UpdateFile& file, bool manual);

}  // namespace sillage::app

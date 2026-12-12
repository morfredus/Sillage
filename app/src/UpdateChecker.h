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

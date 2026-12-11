// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// New-version check: one plain HTTPS request to GitHub for the releases of the project. Nothing about the person or
// the photos is sent. The comparison and the choice of the release are the engine's (sillage::newerRelease).
#pragma once

#include <QObject>
#include <QUrl>

class QNetworkAccessManager;
class QWidget;

namespace sillage::app {

// What the person decided in the settings.
struct UpdateSettings {
    bool check = false;       // look once a day
    bool prereleases = false; // also tell about beta and rc
    QString lastCheck;        // ISO date of the last answer read
};
UpdateSettings updateSettings();
void saveUpdateSettings(const UpdateSettings& settings);

// True when the daily check is due: switched on, and not yet answered today.
bool updateCheckDue(const UpdateSettings& settings, const QString& today);

// Repository whose releases are read.
inline const char* kReleasesRepo = "morfredus/sillage";

class UpdateChecker : public QObject {
    Q_OBJECT
public:
    explicit UpdateChecker(QObject* parent = nullptr);
    // A test points it to a server of its own.
    void setEndpoint(const QUrl& url) { endpoint_ = url; }
    void check(bool includePrereleases);

signals:
    // ok: the answer was read. `version` is empty when nothing newer exists. `error` is set when ok is false.
    void finished(bool ok, const QString& version, const QString& url, const QString& notes, const QString& error);

private:
    QNetworkAccessManager* net_;
    QUrl endpoint_;
};

// Tells what the check found, with the release text. `manual`: also say "up to date", and say errors.
void reportUpdate(QWidget* parent, bool ok, const QString& version, const QString& url, const QString& notes, const QString& error,
                  bool manual);

}  // namespace sillage::app

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "UpdateChecker.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>
#include <QTextBrowser>
#include <QVBoxLayout>

#include "Languages.h"
#include "sillage/updates.h"

namespace sillage::app {

UpdateSettings updateSettings() {
    QSettings s;
    return {s.value(QStringLiteral("updates/check"), false).toBool(), s.value(QStringLiteral("updates/prereleases"), false).toBool(),
            s.value(QStringLiteral("updates/lastCheck")).toString()};
}

void saveUpdateSettings(const UpdateSettings& settings) {
    QSettings s;
    s.setValue(QStringLiteral("updates/check"), settings.check);
    s.setValue(QStringLiteral("updates/prereleases"), settings.prereleases);
    s.setValue(QStringLiteral("updates/lastCheck"), settings.lastCheck);
}

bool updateCheckDue(const UpdateSettings& settings, const QString& today) { return settings.check && settings.lastCheck != today; }

UpdateChecker::UpdateChecker(QObject* parent)
    : QObject(parent),
      net_(new QNetworkAccessManager(this)),
      endpoint_(QStringLiteral("https://api.github.com/repos/%1/releases?per_page=20").arg(QString::fromLatin1(kReleasesRepo))) {}

void UpdateChecker::check(bool includePrereleases) {
    QNetworkRequest request(endpoint_);
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("sillage/%1").arg(QCoreApplication::applicationVersion()));
    request.setTransferTimeout(10000);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply* reply = net_->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, includePrereleases] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit finished(false, {}, {}, {}, reply->errorString());
            return;
        }
        const QByteArray body = reply->readAll();
        const std::string current = QCoreApplication::applicationVersion().toStdString();
        const auto release = newerRelease(std::string_view(body.constData(), static_cast<std::size_t>(body.size())), current, includePrereleases);
        if (!release) {
            emit finished(true, {}, {}, {}, {});
            return;
        }
        const QString notes = QString::fromStdString(releaseNotesFor(release->notes, initialLanguage().toStdString()));
        emit finished(true, QString::fromStdString(release->version), QString::fromStdString(release->url), notes, {});
    });
}

void reportUpdate(QWidget* parent, bool ok, const QString& version, const QString& url, const QString& notes, const QString& error,
                  bool manual) {
    const QString title = QCoreApplication::translate("UpdateCheck", "Update check");
    if (!ok) {
        if (manual) QMessageBox::warning(parent, title, QCoreApplication::translate("UpdateCheck", "Could not check for updates: %1").arg(error));
        return;
    }
    if (version.isEmpty()) {
        if (manual) QMessageBox::information(parent, title, QCoreApplication::translate("UpdateCheck", "This version is up to date."));
        return;
    }
    QDialog dialog(parent);
    dialog.setWindowTitle(title);
    dialog.resize(560, 440);
    auto* layout = new QVBoxLayout(&dialog);
    layout->addWidget(new QLabel(QCoreApplication::translate("UpdateCheck", "A new version is available: %1 (this one is %2). Open the download page?")
                                     .arg(version, QCoreApplication::applicationVersion())));
    if (!notes.isEmpty()) {
        layout->addWidget(new QLabel(QCoreApplication::translate("UpdateCheck", "What changes:")));
        auto* box = new QTextBrowser;
        box->setOpenExternalLinks(true);
        box->setMarkdown(notes);
        layout->addWidget(box, 1);
    }
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Yes | QDialogButtonBox::No);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    if (dialog.exec() == QDialog::Accepted) QDesktopServices::openUrl(QUrl(url));
}

}  // namespace sillage::app

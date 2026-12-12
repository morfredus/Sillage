// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "UpdateChecker.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileInfo>
#include <QLocale>
#include <QPushButton>
#include <QSysInfo>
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
    return {s.value(QStringLiteral("updates/check"), true).toBool(), s.value(QStringLiteral("updates/prereleases"), false).toBool(),
            s.value(QStringLiteral("updates/lastCheck")).toString()};
}

void saveUpdateSettings(const UpdateSettings& settings) {
    QSettings s;
    s.setValue(QStringLiteral("updates/check"), settings.check);
    s.setValue(QStringLiteral("updates/prereleases"), settings.prereleases);
    s.setValue(QStringLiteral("updates/lastCheck"), settings.lastCheck);
}

bool updateCheckDue(const UpdateSettings& settings, const QString& today) { return settings.check && settings.lastCheck != today; }

sillage::Platform platformFor(const QString& os, const QString& arch, const QString& appDir, bool appImage) {
    sillage::Platform p;
    p.arch = arch.toStdString();
    if (os == QLatin1String("windows")) {
        p.os = "windows";
        // The installer leaves its uninstaller next to the program; a program without one was unpacked from the archive.
        p.packaging = QFileInfo::exists(QDir(appDir).filePath(QStringLiteral("unins000.exe"))) ? "installer" : "portable";
    } else if (os == QLatin1String("linux")) {
        p.os = "linux";
        if (appImage) p.packaging = "appimage";
        else if (appDir.startsWith(QLatin1String("/usr/"))) p.packaging = "deb";  // else a build of the person's own: no guess
    }
    return p;
}

sillage::Platform currentPlatform() {
#ifdef Q_OS_WIN
    const QString os = QStringLiteral("windows");
#elif defined(Q_OS_LINUX)
    const QString os = QStringLiteral("linux");
#else
    const QString os;
#endif
    return platformFor(os, QSysInfo::currentCpuArchitecture(), QCoreApplication::applicationDirPath(), !qEnvironmentVariableIsEmpty("APPIMAGE"));
}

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
            emit finished(false, {}, {}, {}, reply->errorString(), {});
            return;
        }
        const QByteArray body = reply->readAll();
        const std::string current = QCoreApplication::applicationVersion().toStdString();
        const auto release = newerRelease(std::string_view(body.constData(), static_cast<std::size_t>(body.size())), current, includePrereleases);
        if (!release) {
            emit finished(true, {}, {}, {}, {}, {});
            return;
        }
        const QString notes = QString::fromStdString(releaseNotesFor(release->notes, initialLanguage().toStdString()));
        UpdateFile file;
        if (const auto asset = chooseAsset(*release, currentPlatform())) {
            file = {QString::fromStdString(asset->name), QString::fromStdString(asset->url), asset->size};
        }
        emit finished(true, QString::fromStdString(release->version), QString::fromStdString(release->url), notes, {}, file);
    });
}

void reportUpdate(QWidget* parent, bool ok, const QString& version, const QString& url, const QString& notes, const QString& error,
                  const UpdateFile& file, bool manual) {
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
    layout->addWidget(new QLabel(QCoreApplication::translate("UpdateCheck", "A new version is available: %1 (this one is %2).")
                                     .arg(version, QCoreApplication::applicationVersion())));
    if (!notes.isEmpty()) {
        layout->addWidget(new QLabel(QCoreApplication::translate("UpdateCheck", "What changes:")));
        auto* box = new QTextBrowser;
        box->setOpenExternalLinks(true);
        box->setMarkdown(notes);
        layout->addWidget(box, 1);
    }
    // The release page is the default: it holds the notes, the checksums and the signatures. The direct button is a
    // shortcut to the file made for this machine; the browser downloads it, the program does not.
    auto* buttons = new QDialogButtonBox;
    auto* page = buttons->addButton(QCoreApplication::translate("UpdateCheck", "See the release"), QDialogButtonBox::AcceptRole);
    QPushButton* direct = nullptr;
    if (!file.name.isEmpty()) {
        const QString size = file.size > 0 ? QLocale().formattedDataSize(file.size) : QString();
        const QString label = QCoreApplication::translate("UpdateCheck", "Download for this computer");
        direct = buttons->addButton(label, QDialogButtonBox::ActionRole);
        direct->setToolTip(size.isEmpty() ? file.name : QStringLiteral("%1 (%2)").arg(file.name, size));
    }
    buttons->addButton(QCoreApplication::translate("UpdateCheck", "Later"), QDialogButtonBox::RejectRole);
    page->setDefault(true);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    bool wantsFile = false;
    if (direct) {
        QObject::connect(direct, &QPushButton::clicked, &dialog, [&] {
            wantsFile = true;
            dialog.accept();
        });
        const bool linux = file.name.endsWith(QLatin1String(".deb")) || file.name.endsWith(QLatin1String(".AppImage"));
        QString text = direct->toolTip();
        if (linux) text += QCoreApplication::translate("UpdateCheck", "\nThe Linux packages are signed: the signature and the checksums are on the release page.");
        auto* note = new QLabel(text);
        note->setWordWrap(true);
        layout->addWidget(note);
    }
    layout->addWidget(buttons);
    if (dialog.exec() == QDialog::Accepted) QDesktopServices::openUrl(QUrl(wantsFile ? file.url : url));
}

}  // namespace sillage::app

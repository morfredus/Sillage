// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The new-version check against a small server of this process: a newer release, up to date, an error, and when the
// daily check is due. No network is used.
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QEventLoop>
#include <QSettings>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

#include "UpdateChecker.h"
#include "check.h"

using namespace sillage::app;

namespace {

struct Answer {
    bool ok = false;
    QString version, url, notes, error;
    UpdateFile file;
};

// Serves `body` with `status` to every request, then closes.
class Server : public QTcpServer {
public:
    Server(int status, QByteArray body) : status_(status), body_(std::move(body)) {
        connect(this, &QTcpServer::newConnection, this, [this] {
            while (QTcpSocket* s = nextPendingConnection()) {
                connect(s, &QTcpSocket::readyRead, s, [this, s] {
                    requests_ << s->readAll();
                    const QByteArray head = "HTTP/1.1 " + QByteArray::number(status_) + " X\r\nContent-Type: application/json\r\nContent-Length: " +
                                            QByteArray::number(body_.size()) + "\r\nConnection: close\r\n\r\n";
                    s->write(head + body_);
                    s->disconnectFromHost();
                });
            }
        });
    }
    QByteArrayList requests_;

private:
    int status_;
    QByteArray body_;
};

Answer ask(const QUrl& url, bool prereleases) {
    UpdateChecker checker;
    checker.setEndpoint(url);
    Answer out;
    QEventLoop loop;
    QObject::connect(&checker, &UpdateChecker::finished, [&](bool ok, const QString& v, const QString& u, const QString& n, const QString& e, const UpdateFile& f) {
        out = {ok, v, u, n, e, f};
        loop.quit();
    });
    QTimer::singleShot(15000, &loop, &QEventLoop::quit);
    checker.check(prereleases);
    loop.exec();
    return out;
}

}  // namespace

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("sillage-test"));
    QCoreApplication::setApplicationName(QStringLiteral("test-update"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.8.0"));
    QSettings().clear();

    const QByteArray releases = R"([
      {"tag_name":"v0.9.0","html_url":"https://github.com/morfredus/sillage/releases/tag/v0.9.0","body":"English news.\n\n---\n\nNouveautes."},
      {"tag_name":"v1.0.0-rc.1","html_url":"https://github.com/morfredus/sillage/releases/tag/v1.0.0-rc.1","prerelease":true,"body":"candidate"},
      {"tag_name":"v0.8.0","html_url":"https://github.com/morfredus/sillage/releases/tag/v0.8.0","body":"current"}])";

    {
        Server server(200, releases);
        CHECK(server.listen(QHostAddress::LocalHost));
        const QUrl url(QStringLiteral("http://127.0.0.1:%1/releases").arg(server.serverPort()));
        const Answer a = ask(url, false);
        CHECK(a.ok);
        CHECK_EQ(a.version.toStdString(), std::string("0.9.0"));
        CHECK_EQ(a.url.toStdString(), std::string("https://github.com/morfredus/sillage/releases/tag/v0.9.0"));
        CHECK_EQ(a.notes.toStdString(), std::string("English news."));          // the language of the program: English
        CHECK_EQ(server.requests_.size(), 1);
        // Only a plain GET with the program's name: nothing about the person or the photos.
        const QByteArray request = server.requests_[0];
        CHECK(request.startsWith("GET /releases"));
        CHECK(request.contains("sillage/0.8.0"));
        CHECK(!request.contains("Cookie") && !request.contains("Authorization"));

        const Answer withCandidates = ask(url, true);
        CHECK_EQ(withCandidates.version.toStdString(), std::string("1.0.0-rc.1"));

        QCoreApplication::setApplicationVersion(QStringLiteral("1.0.0"));
        const Answer upToDate = ask(url, false);
        CHECK(upToDate.ok && upToDate.version.isEmpty());                         // nothing newer: said as such
        QCoreApplication::setApplicationVersion(QStringLiteral("0.8.0"));
    }
    {
        Server broken(500, "{\"message\":\"oops\"}");
        CHECK(broken.listen(QHostAddress::LocalHost));
        const Answer a = ask(QUrl(QStringLiteral("http://127.0.0.1:%1/").arg(broken.serverPort())), false);
        CHECK(!a.ok && !a.error.isEmpty());
        Server limited(403, "{\"message\":\"rate limit\"}");
        CHECK(limited.listen(QHostAddress::LocalHost));
        CHECK(!ask(QUrl(QStringLiteral("http://127.0.0.1:%1/").arg(limited.serverPort())), false).ok);
    }
    {
        // Nobody listens: the check fails cleanly, it never hangs.
        quint16 port;
        { QTcpServer s; s.listen(QHostAddress::LocalHost); port = s.serverPort(); }
        const Answer a = ask(QUrl(QStringLiteral("http://127.0.0.1:%1/").arg(port)), false);
        CHECK(!a.ok);
    }

    // How this copy was installed, which tells the file that replaces it (every case, without touching the machine).
    {
        const QString dir = QDir::tempPath() + QStringLiteral("/sillage-test-platform");
        QDir(dir).removeRecursively();
        QDir().mkpath(dir);
        const auto windows = platformFor(QStringLiteral("windows"), QStringLiteral("x86_64"), dir, false);
        CHECK(windows.os == "windows" && windows.arch == "x86_64" && windows.packaging == "portable");  // no uninstaller: unpacked
        QFile uninstaller(dir + QStringLiteral("/unins000.exe"));
        CHECK(uninstaller.open(QIODevice::WriteOnly));
        uninstaller.close();
        CHECK(platformFor(QStringLiteral("windows"), QStringLiteral("x86_64"), dir, false).packaging == "installer");
        CHECK(platformFor(QStringLiteral("linux"), QStringLiteral("x86_64"), QStringLiteral("/tmp/.mount_x/usr/bin"), true).packaging == "appimage");
        CHECK(platformFor(QStringLiteral("linux"), QStringLiteral("x86_64"), QStringLiteral("/usr/bin"), false).packaging == "deb");
        CHECK(platformFor(QStringLiteral("linux"), QStringLiteral("arm64"), QStringLiteral("/usr/bin"), false).arch == "arm64");
        CHECK(platformFor(QStringLiteral("linux"), QStringLiteral("x86_64"), QStringLiteral("/home/me/build/app"), false).packaging.empty());  // own build: no guess
        CHECK(platformFor(QStringLiteral("macos"), QStringLiteral("arm64"), dir, false).os.empty());
        QDir(dir).removeRecursively();
    }

    // AppImageUpdate: found in the folders given (the command line, or its AppImage), and run on the AppImage with the environment of the one that
    // runs this program taken out. A shell script stands for the tool. AppImages are a Linux matter: the test needs `sh`, the executable bit and
    // POSIX paths, so it is not run on Windows (where nothing is ever offered: there is no AppImage).
#ifdef Q_OS_LINUX
    {
        const QString dir = QDir::tempPath() + QStringLiteral("/sillage-test-appimageupdate");
        QDir(dir).removeRecursively();
        QDir().mkpath(dir + QStringLiteral("/empty"));
        const auto script = [&dir](const QString& name, const QString& body, bool executable = true) {
            QFile f(dir + QLatin1Char('/') + name);
            if (!f.open(QIODevice::WriteOnly)) return QString();
            f.write(("#!/bin/sh\n" + body + "\n").toUtf8());
            f.close();
            if (executable) f.setPermissions(f.permissions() | QFileDevice::ExeOwner | QFileDevice::ExeGroup | QFileDevice::ExeOther);
            return f.fileName();
        };
        CHECK(findAppImageUpdateTool({dir + QStringLiteral("/empty"), dir + QStringLiteral("/missing")}).isEmpty());
        script(QStringLiteral("appimageupdatetool"), QStringLiteral("exit 0"), false);                                   // not executable: not a tool
        CHECK(findAppImageUpdateTool({dir}).isEmpty());
        const QString tool = script(QStringLiteral("appimageupdatetool-x86_64.AppImage"), QStringLiteral("echo \"args: $@\"; echo \"env: [$APPIMAGE][$APPDIR]\"; echo done; exit 0"));
        CHECK(findAppImageUpdateTool({dir + QStringLiteral("/empty"), dir}) == tool);                                     // the AppImage of the tool
        const QString plain = script(QStringLiteral("appimageupdatetool"), QStringLiteral("exit 3"));
        CHECK(findAppImageUpdateTool({dir}) == plain);                                                                    // the command line first
        CHECK(appImageToolDirs(QStringLiteral("/home/me/Apps/sillage.AppImage")).contains(QStringLiteral("/home/me/Apps")));
        CHECK(runningAppImage().isEmpty() || QFileInfo(runningAppImage()).isFile());

        qputenv("APPIMAGE", "/mnt/sillage.AppImage");
        qputenv("APPDIR", "/tmp/.mount_x");
        const InPlaceResult ok = runAppImageUpdate(nullptr, tool, QStringLiteral("/home/me/sillage.AppImage"));
        CHECK(ok.ok && ok.started);
        CHECK(ok.output.contains(QStringLiteral("args: /home/me/sillage.AppImage")));
        CHECK(ok.output.contains(QStringLiteral("env: [][]")));      // nothing of this AppImage leaks into the tool
        const InPlaceResult failed = runAppImageUpdate(nullptr, plain, QStringLiteral("/x.AppImage"));
        CHECK(!failed.ok && failed.started);                           // an exit code that is not 0
        const InPlaceResult none = runAppImageUpdate(nullptr, dir + QStringLiteral("/nothing-here"), QStringLiteral("/x.AppImage"));
        CHECK(!none.ok && !none.started && !none.output.isEmpty());   // it could not be run
        const QString slow = script(QStringLiteral("slow-tool"), QStringLiteral("echo start; sleep 30"));
        const InPlaceResult stopped = runAppImageUpdate(nullptr, slow, QStringLiteral("/x.AppImage"), 300);
        CHECK(!stopped.ok && stopped.output.contains(QStringLiteral("start")));   // given up after the time allowed
        qunsetenv("APPIMAGE");
        qunsetenv("APPDIR");
        QDir(dir).removeRecursively();
    }
#else
    CHECK(runningAppImage().isEmpty());   // no AppImage runs this program: no button, whatever the machine holds
#endif

    // The daily check: on by default, once a day, and off when the person switched it off.
    UpdateSettings s = updateSettings();
    CHECK(s.check && !s.prereleases && s.lastCheck.isEmpty());
    CHECK(updateCheckDue(s, QStringLiteral("2026-12-11")));
    s.check = false;
    saveUpdateSettings(s);
    CHECK(!updateSettings().check);
    CHECK(!updateCheckDue(updateSettings(), QStringLiteral("2026-12-11")));
    s.check = true;
    saveUpdateSettings(s);
    CHECK(updateCheckDue(updateSettings(), QStringLiteral("2026-12-11")));
    s.lastCheck = QStringLiteral("2026-12-11");
    saveUpdateSettings(s);
    CHECK(!updateCheckDue(updateSettings(), QStringLiteral("2026-12-11")));
    CHECK(updateCheckDue(updateSettings(), QStringLiteral("2026-12-12")));

    QSettings().clear();
    return TEST_RESULT();
}

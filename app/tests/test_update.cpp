// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The new-version check against a small server of this process: a newer release, up to date, an error, and when the
// daily check is due. No network is used.
#include <QCoreApplication>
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
    QObject::connect(&checker, &UpdateChecker::finished, [&](bool ok, const QString& v, const QString& u, const QString& n, const QString& e) {
        out = {ok, v, u, n, e};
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

    // The daily check: off by default, once a day when on.
    UpdateSettings s = updateSettings();
    CHECK(!s.check && !s.prereleases && s.lastCheck.isEmpty());
    CHECK(!updateCheckDue(s, QStringLiteral("2026-12-11")));
    s.check = true;
    saveUpdateSettings(s);
    CHECK(updateSettings().check);
    CHECK(updateCheckDue(updateSettings(), QStringLiteral("2026-12-11")));
    s.lastCheck = QStringLiteral("2026-12-11");
    saveUpdateSettings(s);
    CHECK(!updateCheckDue(updateSettings(), QStringLiteral("2026-12-11")));
    CHECK(updateCheckDue(updateSettings(), QStringLiteral("2026-12-12")));

    QSettings().clear();
    return TEST_RESULT();
}

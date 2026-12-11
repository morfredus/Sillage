// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "SingleInstance.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QLocalServer>
#include <QLocalSocket>

namespace sillage::app {

SingleInstance::SingleInstance(const QString& key, QObject* parent) : QObject(parent) {
    QString user = qEnvironmentVariable("USERNAME");
    if (user.isEmpty()) user = qEnvironmentVariable("USER");
    name_ = key + QLatin1Char('-') + user;
}

bool SingleInstance::handOver(const QStringList& folders) {
    QLocalSocket socket;
    socket.connectToServer(name_);
    if (!socket.waitForConnected(500)) return false;
    socket.write(QJsonDocument(QJsonArray::fromStringList(folders)).toJson(QJsonDocument::Compact));
    socket.waitForBytesWritten(1000);
    socket.disconnectFromServer();
    return true;
}

bool SingleInstance::listen() {
    server_ = new QLocalServer(this);
    server_->setSocketOptions(QLocalServer::UserAccessOption);
    QLocalServer::removeServer(name_);  // what a crashed run left behind (this is only called when nobody answered)
    if (!server_->listen(name_)) return false;
    connect(server_, &QLocalServer::newConnection, this, [this] {
        while (QLocalSocket* socket = server_->nextPendingConnection()) {
            connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
            // The request is short and sent in one write: read it when it has all arrived.
            connect(socket, &QLocalSocket::readyRead, this, [this, socket] {
                const QJsonDocument doc = QJsonDocument::fromJson(socket->readAll());
                if (!doc.isArray()) return;
                QStringList folders;
                for (const QJsonValue& v : doc.array()) {
                    if (v.isString()) folders << v.toString();
                }
                emit received(folders);
            });
        }
    });
    return true;
}

}  // namespace sillage::app

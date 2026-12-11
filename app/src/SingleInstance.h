// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// One window per person: a second launch (from the file manager's "Add to sillage") hands its request to the first
// one and leaves. The channel is a local socket, named after the person: nothing leaves the machine.
#pragma once

#include <QObject>
#include <QStringList>

class QLocalServer;

namespace sillage::app {

class SingleInstance : public QObject {
    Q_OBJECT
public:
    // `key` names the channel; the user name is added so two people on one machine do not meet.
    explicit SingleInstance(const QString& key, QObject* parent = nullptr);

    // Hands `folders` to the instance that already runs (an empty list only asks it to come forward).
    // True when there was one: this process has then nothing left to do.
    bool handOver(const QStringList& folders);
    // Becomes the instance others hand over to. False when the channel cannot be opened (the program then simply runs).
    bool listen();

signals:
    void received(const QStringList& folders);

private:
    QString name_;
    QLocalServer* server_ = nullptr;
};

}  // namespace sillage::app

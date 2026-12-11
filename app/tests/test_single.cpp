// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// One window per person: a second launch hands its folders to the first and finds nobody when none runs.
#include <QCoreApplication>
#include <QEventLoop>
#include <QTimer>
#include <thread>

#include "SingleInstance.h"
#include "check.h"

using namespace sillage::app;

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const QString key = QStringLiteral("sillage-test-single-%1").arg(QCoreApplication::applicationPid());

    // Nobody runs yet.
    {
        SingleInstance alone(key);
        CHECK(!alone.handOver({QStringLiteral("/x")}));
    }

    SingleInstance first(key);
    CHECK(first.listen());
    QList<QStringList> got;
    QEventLoop loop;
    QObject::connect(&first, &SingleInstance::received, [&](const QStringList& folders) {
        got << folders;
        if (got.size() == 2) loop.quit();
    });
    QTimer::singleShot(10000, &loop, &QEventLoop::quit);

    // The second launch is another process in real life: a thread of its own stands for it.
    bool sent1 = false, sent2 = false;
    std::thread second([&] {
        SingleInstance other(key);
        sent1 = other.handOver({QStringLiteral("/photos/two words"), QString::fromUtf8("C:/Users/x/\xC3\xA9t\xC3\xA9")});
        sent2 = other.handOver({});   // only asks the window to come forward
    });
    loop.exec();
    second.join();
    CHECK(sent1 && sent2);
    CHECK_EQ(got.size(), 2);
    if (got.size() == 2) {
        CHECK_EQ(got[0].size(), 2);
        CHECK_EQ(got[0][0].toStdString(), std::string("/photos/two words"));
        CHECK_EQ(got[0][1].toStdString(), std::string("C:/Users/x/\xC3\xA9t\xC3\xA9"));
        CHECK(got[1].isEmpty());
    }
    return TEST_RESULT();
}

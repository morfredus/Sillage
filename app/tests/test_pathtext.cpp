// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// A path between the window and the engine: compared and shown the way the engine and the system write it.
#include <QApplication>

#include "PathText.h"
#include "check.h"

using namespace sillage::app;

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    CHECK(samePath(QStringLiteral("/photos/2024"), QStringLiteral("/photos/2024/")));      // a slash at the end says nothing
    CHECK(samePath(QStringLiteral("/photos//2024"), QStringLiteral("/photos/2024")));
    CHECK(!samePath(QStringLiteral("/photos/2024"), QStringLiteral("/photos/2025")));
    CHECK_EQ(enginePath(QStringLiteral("/photos/2024/")), std::string("/photos/2024"));
#ifdef Q_OS_WIN
    CHECK(samePath(QStringLiteral("C:\\Photos\\2024\\"), QStringLiteral("c:/photos/2024")));   // separators and case do not matter
    CHECK_EQ(enginePath(QStringLiteral("C:\\Photos\\2024\\")), std::string("C:/Photos/2024"));
    CHECK_EQ(shownPath("C:/Photos/2024").toStdString(), std::string("C:\\Photos\\2024"));
#else
    CHECK(!samePath(QStringLiteral("/Photos/2024"), QStringLiteral("/photos/2024")));          // the case is a difference on Linux
    CHECK_EQ(shownPath("/photos/2024").toStdString(), std::string("/photos/2024"));
#endif
    return 0;
}

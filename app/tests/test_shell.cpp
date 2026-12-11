// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The "Add to sillage" entry of the file manager's menu: written, found, run (Linux), removed. Windows works on a
// throwaway registry key and Linux on a throwaway home: the real menu of the person is never touched.
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSettings>
#include <QTemporaryDir>

#include "ShellIntegration.h"
#include "check.h"

using namespace sillage::app;

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    CHECK(shellIntegrationSupported());
    QString error;
    ShellPlaces places;
    QTemporaryDir home;

#ifdef Q_OS_WIN
    const QString root = QStringLiteral("HKEY_CURRENT_USER\\Software\\sillage-test-shell");
    places.registryRoot = root + QStringLiteral("\\Classes");
    CHECK(!shellIntegrationInstalled(places));
    CHECK(installShellIntegration(QStringLiteral("C:/Programs/sillage/sillage.exe"), QStringLiteral("Add to sillage"), places, &error));
    CHECK(shellIntegrationInstalled(places));
    QSettings registry(places.registryRoot, QSettings::NativeFormat);
    CHECK_EQ(registry.value(QStringLiteral("Directory/shell/sillage/Default")).toString().toStdString(), std::string("Add to sillage"));
    CHECK_EQ(registry.value(QStringLiteral("Directory/shell/sillage/command/Default")).toString().toStdString(),
             std::string("\"C:\\Programs\\sillage\\sillage.exe\" --add-folder \"%1\""));
    CHECK_EQ(registry.value(QStringLiteral("Directory/Background/shell/sillage/command/Default")).toString().toStdString(),
             std::string("\"C:\\Programs\\sillage\\sillage.exe\" --add-folder \"%V\""));
    // Installing twice is the same as once.
    CHECK(installShellIntegration(QStringLiteral("C:/Programs/sillage/sillage.exe"), QStringLiteral("Ajouter à sillage"), places, &error));
    CHECK_EQ(registry.value(QStringLiteral("Directory/shell/sillage/Default")).toString().toStdString(), std::string("Ajouter \xC3\xA0 sillage"));
    CHECK(removeShellIntegration(places, &error));
    CHECK(!shellIntegrationInstalled(places));
    QSettings("HKEY_CURRENT_USER\\Software", QSettings::NativeFormat).remove(QStringLiteral("sillage-test-shell"));
#else
    places.home = home.path();
    // A stand-in program that prints what it receives, one argument per line.
    const QString fake = home.filePath("fake sillage");
    {
        QFile f(fake);
        CHECK(f.open(QIODevice::WriteOnly));
        f.write("#!/bin/sh\nfor a in \"$@\"; do printf '%s\\n' \"$a\"; done\n");
        f.setPermissions(f.permissions() | QFileDevice::ExeOwner);
    }
    CHECK(!shellIntegrationInstalled(places));
    CHECK(installShellIntegration(fake, QStringLiteral("Add to Sillage"), places, &error));
    CHECK(shellIntegrationInstalled(places));
    const QString script = home.filePath(".local/share/nautilus/scripts/Add to Sillage");
    const QString menu = home.filePath(".local/share/kio/servicemenus/sillage-add-folder.desktop");
    CHECK(QFileInfo(script).isExecutable());
    QFile m(menu);
    CHECK(m.open(QIODevice::ReadOnly));
    const QString desktop = QString::fromUtf8(m.readAll());
    CHECK(desktop.contains(QStringLiteral("Name=Add to Sillage")) && desktop.contains(QStringLiteral("--add-folder %F")));
    CHECK(desktop.contains(QStringLiteral("MimeType=inode/directory;")));

    // Nautilus hands over the selection one path per line: the script keeps the folders, with their spaces.
    QDir().mkpath(home.filePath("photos/two words"));
    QDir().mkpath(home.filePath("photos/plain"));
    {
        QFile f(home.filePath("photos/file.txt"));
        CHECK(f.open(QIODevice::WriteOnly));
    }
    QProcess run;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("NAUTILUS_SCRIPT_SELECTED_FILE_PATHS"),
               home.filePath("photos/two words") + "\n" + home.filePath("photos/file.txt") + "\n" + home.filePath("photos/plain") + "\n");
    run.setProcessEnvironment(env);
    run.start(script, {});
    CHECK(run.waitForFinished(10000));
    const QStringList lines = QString::fromUtf8(run.readAllStandardOutput()).split('\n', Qt::SkipEmptyParts);
    CHECK_EQ(lines.size(), 3);
    if (lines.size() == 3) {
        CHECK_EQ(lines[0].toStdString(), std::string("--add-folder"));
        CHECK_EQ(lines[1].toStdString(), home.filePath("photos/two words").toStdString());
        CHECK_EQ(lines[2].toStdString(), home.filePath("photos/plain").toStdString());
    }

    CHECK(removeShellIntegration(places, &error));
    CHECK(!shellIntegrationInstalled(places));
    CHECK(!QFileInfo::exists(script) && !QFileInfo::exists(menu));
    CHECK(removeShellIntegration(places, &error));   // nothing left: still fine

    // The script written by 0.10.0-beta.1 had a lower case name: it still counts as installed, and removing takes it away.
    const QString legacy = home.filePath(".local/share/nautilus/scripts/Add to sillage");
    {
        QFile f(legacy);
        CHECK(f.open(QIODevice::WriteOnly));
    }
    CHECK(shellIntegrationInstalled(places));
    CHECK(removeShellIntegration(places, &error));
    CHECK(!QFileInfo::exists(legacy) && !shellIntegrationInstalled(places));
    // Installing over it leaves one entry only.
    {
        QFile f(legacy);
        CHECK(f.open(QIODevice::WriteOnly));
    }
    CHECK(installShellIntegration(fake, QStringLiteral("Add to Sillage"), places, &error));
    CHECK(!QFileInfo::exists(legacy) && QFileInfo(script).isExecutable());
    CHECK(removeShellIntegration(places, &error));
#endif
    return TEST_RESULT();
}

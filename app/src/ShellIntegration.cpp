// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "ShellIntegration.h"

#include <QDir>
#include <QFile>
#include <QFileDevice>
#include <QFileInfo>
#include <QSettings>

namespace sillage::app {

bool shellIntegrationSupported() {
#if defined(Q_OS_WIN) || defined(Q_OS_LINUX)
    return true;
#else
    return false;
#endif
}

#ifdef Q_OS_WIN

namespace {
// Two places: a click on a folder (%1) and a click on the background of an open folder (%V).
struct Entry { const char* key; const char* argument; };
const Entry kEntries[] = {{"Directory/shell/sillage", "%1"}, {"Directory/Background/shell/sillage", "%V"}};
}  // namespace

bool shellIntegrationInstalled(const ShellPlaces& places) {
    QSettings registry(places.registryRoot, QSettings::NativeFormat);
    return registry.contains(QStringLiteral("Directory/shell/sillage/command/Default"));
}

bool installShellIntegration(const QString& executable, const QString& label, const ShellPlaces& places, QString* error) {
    QSettings registry(places.registryRoot, QSettings::NativeFormat);
    const QString exe = QDir::toNativeSeparators(executable);
    for (const Entry& e : kEntries) {
        const QString base = QString::fromLatin1(e.key);
        registry.setValue(base + QStringLiteral("/Default"), label);
        registry.setValue(base + QStringLiteral("/Icon"), QStringLiteral("\"%1\",0").arg(exe));
        registry.setValue(base + QStringLiteral("/command/Default"), QStringLiteral("\"%1\" --add-folder \"%2\"").arg(exe, QString::fromLatin1(e.argument)));
    }
    registry.sync();
    if (registry.status() != QSettings::NoError) {
        if (error) *error = QStringLiteral("the registry refused the entry");
        return false;
    }
    return true;
}

bool removeShellIntegration(const ShellPlaces& places, QString* error) {
    QSettings registry(places.registryRoot, QSettings::NativeFormat);
    for (const Entry& e : kEntries) registry.remove(QString::fromLatin1(e.key));
    registry.sync();
    if (registry.status() != QSettings::NoError) {
        if (error) *error = QStringLiteral("the registry refused the change");
        return false;
    }
    return true;
}

#else  // Linux (and anything else: nothing is installed)

namespace {
QString baseOf(const ShellPlaces& places) { return places.home.isEmpty() ? QDir::homePath() : places.home; }
// Nautilus lists a script by its file name, so the name is the visible text. Before 0.10.0-beta.2 it was written in lower case:
// that file is still recognised and removed, so a person who had installed it does not keep two entries.
QString nautilusScript(const ShellPlaces& places) { return baseOf(places) + QStringLiteral("/.local/share/nautilus/scripts/Add to Sillage"); }
QString oldNautilusScript(const ShellPlaces& places) { return baseOf(places) + QStringLiteral("/.local/share/nautilus/scripts/Add to sillage"); }
QString dolphinMenu(const ShellPlaces& places) { return baseOf(places) + QStringLiteral("/.local/share/kio/servicemenus/sillage-add-folder.desktop"); }

bool writeFile(const QString& path, const QByteArray& content, bool executable, QString* error) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate) || file.write(content) != content.size()) {
        if (error) *error = file.errorString();
        return false;
    }
    file.close();
    if (executable) file.setPermissions(file.permissions() | QFileDevice::ExeOwner | QFileDevice::ExeGroup | QFileDevice::ExeOther);
    return true;
}
}  // namespace

bool shellIntegrationInstalled(const ShellPlaces& places) {
    return QFileInfo::exists(nautilusScript(places)) || QFileInfo::exists(oldNautilusScript(places)) || QFileInfo::exists(dolphinMenu(places));
}

bool installShellIntegration(const QString& executable, const QString& label, const ShellPlaces& places, QString* error) {
    // Nautilus gives the selection as one path per line; the script keeps the folders among them.
    const QByteArray script =
        "#!/bin/sh\n"
        "# Written by Sillage (Settings, File manager). Removed from the same place.\n"
        "IFS='\n'\n"
        "set --\n"
        "for item in $NAUTILUS_SCRIPT_SELECTED_FILE_PATHS; do\n"
        "    [ -d \"$item\" ] && set -- \"$@\" \"$item\"\n"
        "done\n"
        "[ $# -gt 0 ] && exec \"" + executable.toUtf8() + "\" --add-folder \"$@\"\n";
    // Dolphin: %F gives every selected path, and the program keeps the folders.
    const QByteArray menu =
        "[Desktop Entry]\n"
        "Type=Service\n"
        "ServiceTypes=KonqPopupMenu/Plugin\n"
        "MimeType=inode/directory;\n"
        "Actions=sillageAddFolder;\n"
        "\n"
        "[Desktop Action sillageAddFolder]\n"
        "Name=" + label.toUtf8() + "\n"
        "Exec=\"" + executable.toUtf8() + "\" --add-folder %F\n";
    QFile::remove(oldNautilusScript(places));
    return writeFile(nautilusScript(places), script, true, error) && writeFile(dolphinMenu(places), menu, false, error);
}

bool removeShellIntegration(const ShellPlaces& places, QString* error) {
    bool ok = true;
    for (const QString& path : {nautilusScript(places), oldNautilusScript(places), dolphinMenu(places)}) {
        if (QFileInfo::exists(path) && !QFile::remove(path)) {
            ok = false;
            if (error) *error = path;
        }
    }
    return ok;
}

#endif

}  // namespace sillage::app

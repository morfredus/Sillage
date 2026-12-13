// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include <QApplication>
#include <QDir>
#include <QIcon>
#include <QSettings>
#include <QTimer>

#include "HelpShots.h"
#include "Languages.h"
#include "Fonts.h"
#include "Theme.h"
#include "MainWindow.h"
#include "SingleInstance.h"
#include "sillage/version.h"

namespace {

// `sillage [CATALOG] [--add-folder FOLDER...]`: every argument after --add-folder, up to the next option, is a folder
// (a file manager hands over a whole selection at once).
struct CommandLine {
    QString catalog;
    QStringList folders;
    QString helpShots;   // developer tool: where to write the screenshots of the help
};

CommandLine parseCommandLine(const QStringList& args) {
    CommandLine out;
    bool inFolders = false;
    for (int i = 1; i < args.size(); ++i) {
        if (args[i] == QLatin1String("--help-shots") && i + 1 < args.size()) {
            out.helpShots = args[++i];
        } else if (args[i] == QLatin1String("--add-folder")) {
            inFolders = true;
        } else if (args[i].startsWith(QLatin1String("--"))) {
            inFolders = false;
        } else if (inFolders) {
            out.folders << QDir::cleanPath(args[i]);
        } else if (out.catalog.isEmpty()) {
            out.catalog = args[i];
        }
    }
    return out;
}

}  // namespace

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("sillage"));
    QApplication::setApplicationName(QStringLiteral("sillage"));
    QApplication::setApplicationVersion(QString::fromLatin1(sillage::version()));
    const CommandLine command = parseCommandLine(QApplication::arguments());

    if (!command.helpShots.isEmpty()) {
        // Its own settings, so the screenshots never read or change those of the person who runs it.
        QApplication::setOrganizationName(QStringLiteral("sillage-help-shots"));
        QSettings().clear();
        const int written = sillage::app::takeHelpShots(command.catalog, command.helpShots);
        QSettings().clear();
        return written > 0 ? 0 : 1;
    }

    // One window per person: a second launch only hands its folders over (or brings the first window forward).
    sillage::app::SingleInstance single(QStringLiteral("sillage"));
    if (single.handOver(command.folders)) return 0;

    // One file per size: the system picks the sharpest for the title bar, the taskbar and the switcher.
    QIcon icon;
    for (const int size : {16, 24, 32, 48, 64, 128, 256}) {
        icon.addFile(QStringLiteral(":/icons/sillage-%1.png").arg(size));
    }
    QApplication::setWindowIcon(icon);

    sillage::app::applyLanguage(sillage::app::initialLanguage());
    sillage::app::applyFont(sillage::app::savedFont());  // first: it reads the system font before any change
    sillage::app::applyTheme(sillage::app::savedTheme());
    sillage::app::MainWindow window;
    single.listen();
    QObject::connect(&single, &sillage::app::SingleInstance::received, &window, &sillage::app::MainWindow::handleRequest);
    window.show();

    // A catalog given on the command line, else the one opened last time.
    const QString path = command.catalog.isEmpty() ? QSettings().value(QStringLiteral("lastCatalog")).toString() : command.catalog;
    if (!path.isEmpty()) window.openCatalog(path);
    if (!command.folders.isEmpty()) QTimer::singleShot(0, &window, [&] { window.handleRequest(command.folders); });
    QTimer::singleShot(1000, &window, &sillage::app::MainWindow::startAutoIndexUpdate);  // only if the settings ask for it
    QTimer::singleShot(2500, &window, &sillage::app::MainWindow::startUpdateCheck);  // only if the settings ask for it
    return QApplication::exec();
}

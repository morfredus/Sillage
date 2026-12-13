// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "HelpShots.h"

#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QGroupBox>
#include <QLineEdit>
#include <QSettings>
#include <QStatusBar>
#include <QTabWidget>

#include "AboutDialog.h"
#include "CatalogLocation.h"
#include "FoldersDialog.h"
#include "IndexDialog.h"
#include "IndexStrip.h"
#include "Languages.h"
#include "MainWindow.h"
#include "PreferencesDialog.h"

namespace sillage::app {

namespace {

// The paths shown on the images are invented, so the folder of the machine that took them never appears.
const QString kShownCatalog = QStringLiteral("C:\\Users\\me\\Documents\\sillage\\catalog\\sillage.db");

int save(QWidget& widget, const QString& file, int& written) {
    widget.show();
    QApplication::processEvents();
    if (widget.grab().save(file)) ++written;
    return written;
}

}  // namespace

int takeHelpShots(const QString& catalog, const QString& outputDir) {
    int written = 0;
    for (const Language& language : availableLanguages()) {
        applyLanguage(language.code);
        const QString dir = QDir(outputDir).filePath(language.code);
        QDir().mkpath(dir);
        setCatalogDirectory(QStringLiteral("C:/Users/me/Documents/sillage/catalog"));

        {
            MainWindow window;
            window.resize(1100, 650);
            window.show();
            if (!window.openCatalog(catalog)) return 0;
            window.statusBar()->showMessage(kShownCatalog);
            auto* tabs = window.findChild<QTabWidget*>();
            const char* names[] = {"counts", "cross", "profile", "quality", "compare"};
            for (int i = 0; tabs && i < tabs->count() && i < 5; ++i) {
                tabs->setCurrentIndex(i);
                save(window, QDir(dir).filePath(QStringLiteral("%1.png").arg(QLatin1String(names[i]))), written);
            }
            // The profile with the two periods compared: the box at the top ticked.
            if (tabs && tabs->count() > 2) {
                tabs->setCurrentIndex(2);
                if (auto* box = tabs->widget(2)->findChild<QGroupBox*>()) {
                    box->setChecked(true);
                    QApplication::processEvents();   // the page is rebuilt: let it be laid out before the picture
                    save(window, QDir(dir).filePath(QStringLiteral("periods.png")), written);
                    box->setChecked(false);
                }
            }
            // The band under every tab, with a pass in progress: the whole pass and, below, the folder in hand.
            if (auto* strip = window.findChild<IndexStrip*>()) {
                IndexProgressInfo info;
                info.seen = 2140;
                info.total = 5600;
                info.foldersDone = 1;
                info.foldersTotal = 3;
                info.folderSeen = 840;
                info.folderTotal = 1800;
                info.folder = QStringLiteral("D:\\Photos\\2024");
                strip->onProgress(info);
                save(*strip, QDir(dir).filePath(QStringLiteral("strip.png")), written);
            }
        }
        {
            FoldersDialog folders(catalog);
            save(folders, QDir(dir).filePath(QStringLiteral("folders.png")), written);
        }
        {
            IndexDialog index(catalog);
            // The first field is the catalog's path: show the invented one.
            if (auto* path = index.findChild<QLineEdit*>()) {
                path->setText(kShownCatalog);
                path->setCursorPosition(0);
            }
            save(index, QDir(dir).filePath(QStringLiteral("index.png")), written);
        }
        {
            PreferencesDialog settings;
            // The picture shows the entry on, whatever the state of the machine that takes it.
            for (QCheckBox* box : settings.findChildren<QCheckBox*>()) {
                if (box->text().contains(QStringLiteral("right-click")) || box->text().contains(QStringLiteral("clic droit"))) box->setChecked(true);
            }
            save(settings, QDir(dir).filePath(QStringLiteral("settings.png")), written);
        }
        {
            AboutDialog about;
            save(about, QDir(dir).filePath(QStringLiteral("about.png")), written);
        }
    }
    return written;
}

}  // namespace sillage::app

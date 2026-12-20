// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "HelpShots.h"

#include <QApplication>
#include <QCheckBox>
#include <QCoreApplication>
#include <QDate>
#include <QDir>
#include <QLocale>
#include <QEventLoop>
#include <QFont>
#include <QFontDatabase>
#include <QGroupBox>
#include <QLabel>
#include <QLayout>
#include <QThread>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSettings>
#include <QStringList>
#include <QStatusBar>
#include <QTabWidget>
#include <QTreeWidget>

#include "AboutDialog.h"
#include "CatalogLocation.h"
#include "ContextRulesEditor.h"
#include "FilterPanel.h"
#include "FoldersDialog.h"
#include "IndexDialog.h"
#include "IndexStrip.h"
#include "Languages.h"
#include "MainWindow.h"
#include "PreferencesDialog.h"
#include "ProfileReport.h"
#include "ProfileView.h"
#include "sillage/catalog.h"
#include "sillage/database.h"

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

// The profile is one long page: scroll it to the label that holds `marker` (the heading or the sentence of a part), a little below the top.
// False when no label has it, so a picture is never taken of the wrong part.
bool scrollProfileTo(QWidget& page, const QStringList& markers) {
    auto* area = page.findChild<QScrollArea*>();
    if (!area) return false;
    for (QLabel* label : area->widget()->findChildren<QLabel*>())
        for (const QString& marker : markers)
            if (label->text().contains(marker)) {
                QApplication::processEvents();
                area->ensureWidgetVisible(label, 0, 12);
                // Put the part at the top: ensureWidgetVisible only brings it into view, at the foot when it comes from below.
                area->verticalScrollBar()->setValue(label->mapTo(area->widget(), QPoint(0, 0)).y());
                QApplication::processEvents();
                return true;
            }
    return false;
}

// The ExifTool check runs in another thread: let it answer before the picture, or the label would still say it is looking.
void waitForExiftool(QWidget& window) {
    for (int i = 0; i < 100; ++i) {
        bool looking = false;
        for (const QLabel* label : window.findChildren<QLabel*>())
            if (label->text().startsWith(QLatin1String("Looking for ExifTool")) || label->text().startsWith(QLatin1String("Recherche d'ExifTool"))) looking = true;
        if (!looking) return;
        QApplication::processEvents(QEventLoop::AllEvents, 50);
        QThread::msleep(50);
    }
}

// The base of digiKam found on the machine that takes the pictures is its owner's: show an invented one, as the picture of a digiKam found.
// `context` is the translation context of the window, whose "found" sentence is put back in the state line.
void showInventedDigikam(QWidget& window, const char* context) {
    if (auto* base = window.findChild<QLineEdit*>(QStringLiteral("digikamBase"))) {
        base->setText(QStringLiteral("C:/Users/me/DigiKam/digikam4.db"));
        base->setCursorPosition(0);
    }
    for (QLabel* label : window.findChildren<QLabel*>()) {
        const QString text = label->text();
        if (text.startsWith(QLatin1String("digiKam found")) || text.startsWith(QLatin1String("No digiKam")) || text.startsWith(QLatin1String("This file does not exist")) ||
            text.startsWith(QLatin1String("digiKam trouvé")) || text.startsWith(QLatin1String("Aucun digiKam")) || text.startsWith(QLatin1String("Ce fichier n'existe pas")))
            label->setText(QCoreApplication::translate(context, "digiKam found. Tick the box to read its library too (read only, nothing is changed in digiKam)."));
    }
}

}  // namespace

// The screenshots are taken on a platform with no screen (offscreen), whose "Sans Serif" can resolve to a condensed
// face: the pictures would show stretched letters. A common family is named instead, so they look like the program does.
static void useReadableFont() {
    const QStringList families = QFontDatabase::families();
    for (const char* name : {"Segoe UI", "Noto Sans", "DejaVu Sans", "Liberation Sans", "Arial"}) {
        if (families.contains(QLatin1String(name))) {
            QFont font{QLatin1String(name)};
            font.setPointSize(9);
            QApplication::setFont(font);
            return;
        }
    }
}

int takeHelpShots(const QString& catalog, const QString& outputDir) {
    useReadableFont();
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
            // The cameras are listed under their make in the filter panel: open them, so the pictures show it.
            if (auto* panel = window.findChild<FilterPanel*>()) {
                // The Camera group is the first one: open it and the makes under it.
                if (auto* tree = panel->findChild<QTreeWidget*>(); tree && tree->topLevelItemCount() > 0) {
                    QTreeWidgetItem* top = tree->topLevelItem(0);
                    top->setExpanded(true);
                    for (int k = 0; k < top->childCount(); ++k) top->child(k)->setExpanded(true);
                }
                QApplication::processEvents();
                save(*panel, QDir(dir).filePath(QStringLiteral("filters.png")), written);
            }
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
                // The parts added with the crop: the focal lengths used by lens and by make, and the crops (the same page, scrolled).
                if (scrollProfileTo(*tabs->widget(2), {QStringLiteral("Focal lengths really used"), QStringLiteral("Focales réellement utilisées")}))
                    save(window, QDir(dir).filePath(QStringLiteral("profile-focal.png")), written);
                if (scrollProfileTo(*tabs->widget(2), {QStringLiteral("Crops:"), QStringLiteral("Recadrages :")}))
                    save(window, QDir(dir).filePath(QStringLiteral("profile-crops.png")), written);
                if (scrollProfileTo(*tabs->widget(2), {QStringLiteral("after the crop, by range"), QStringLiteral("recadrage compté, par plage")}))
                    save(window, QDir(dir).filePath(QStringLiteral("profile-crops-chart.png")), written);
                if (auto* area = tabs->widget(2)->findChild<QScrollArea*>()) area->verticalScrollBar()->setValue(0);
                // The same page as a PDF report, to look at (not a picture of the help).
                if (auto* page = qobject_cast<ProfileView*>(tabs->widget(2))) {
                    ReportInfo info;
                    info.title = QStringLiteral("Profile");
                    info.catalog = QStringLiteral("demo");
                    info.scope = QStringLiteral("All the photos of the catalog");
                    info.date = QLocale().toString(QDate::currentDate(), QLocale::LongFormat);
                    info.program = QStringLiteral("Sillage");
                    info.pageFormat = QStringLiteral("Page %1 of %2");
                    if (writeProfilePdf(QDir(dir).filePath(QStringLiteral("profile.pdf")), info, page->reportBlocks()) > 0) ++written;
                }
                // The same page with the contexts side by side: the second box.
                const auto boxes = tabs->widget(2)->findChildren<QGroupBox*>();
                if (boxes.size() > 1 && boxes[1]->isEnabled()) {
                    boxes[1]->setChecked(true);
                    QApplication::processEvents();
                    save(window, QDir(dir).filePath(QStringLiteral("profile-contexts.png")), written);
                    boxes[1]->setChecked(false);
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
            index.show();
            waitForExiftool(index);
            // The first field is the catalog's path: show the invented one.
            if (auto* path = index.findChild<QLineEdit*>()) {
                path->setText(kShownCatalog);
                path->setCursorPosition(0);
            }
            showInventedDigikam(index, "sillage::app::IndexDialog");
            save(index, QDir(dir).filePath(QStringLiteral("index.png")), written);
        }
        {
            // The rules screen, with the rules a person could write for the keywords of the made-up catalog, and its list of keywords open.
            const bool french = language.code == QLatin1String("fr");
            ContextRules rules;
            rules.rules = {{french ? "Rue" : "Street", {"street", "night"}}, {french ? "Voyage" : "Travel", {"travel", "landscape"}}};
            Engine engine;
            std::string error;
            if (auto db = Database::open(catalog.toStdString(), Database::Mode::ReadOnly, &error)) {
                // The made-up catalog has context files in its folders: the picture is of the keyword rules alone, so those are left out.
                auto photos = std::make_shared<Dataset>(*loadDataset(*db).dataset);
                DictColumn none;
                for (std::size_t i = 0; i < photos->rows(); ++i) none.push(Value<std::string>::absent());
                photos->context = none;
                photos->folderContext = none;
                engine.load(photos);
            }
            engine.setContextRules(rules);
            PreferencesDialog settings(nullptr, {}, &engine);
            settings.showContexts();
            settings.resize(880, 640);
            save(settings, QDir(dir).filePath(QStringLiteral("contexts.png")), written);
            for (QPushButton* b : settings.findChildren<QPushButton*>())
                if (b->objectName() == QLatin1String("pickKeywords")) b->click();
            if (auto* list = settings.findChild<QListWidget*>(QStringLiteral("keywords"))) save(*list->window(), QDir(dir).filePath(QStringLiteral("keywords.png")), written);
        }
        {
            PreferencesDialog settings;
            // The picture shows the entry on, whatever the state of the machine that takes it.
            for (QCheckBox* box : settings.findChildren<QCheckBox*>()) {
                if (box->text().contains(QStringLiteral("right-click")) || box->text().contains(QStringLiteral("clic droit"))) box->setChecked(true);
            }
            settings.resize(880, 340);   // the first page is short: the picture does not show an empty window
            save(settings, QDir(dir).filePath(QStringLiteral("settings.png")), written);
            // The Indexing tab, with the ExifTool choice.
            if (auto* tabs = settings.findChild<QTabWidget*>()) {
                tabs->setCurrentIndex(1);
                settings.resize(880, 690);   // tall enough for the whole page: it scrolls in a smaller window
                showInventedDigikam(settings, "sillage::app::PreferencesDialog");
                waitForExiftool(settings);
                save(settings, QDir(dir).filePath(QStringLiteral("settings-indexing.png")), written);
            }
        }
        {
            AboutDialog about;
            about.show();
            QApplication::processEvents();
            // The text wraps: ask the layout how tall it must be at this width, or the last lines can be cut in the picture.
            if (about.layout()) about.resize(about.width(), qMax(about.height(), about.layout()->totalHeightForWidth(about.width())));
            save(about, QDir(dir).filePath(QStringLiteral("about.png")), written);
        }
    }
    return written;
}

}  // namespace sillage::app

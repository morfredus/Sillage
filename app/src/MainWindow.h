// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <string>
#include <vector>

#include <QMainWindow>

#include "sillage/engine.h"

class QActionGroup;
class QCloseEvent;
class QLabel;
class QMenu;
class QPushButton;
class QTabWidget;
class QToolButton;

namespace sillage::app {

class ComparisonView;
class ContextRulesEditor;
class CountsView;
class FilesView;
class FilterPanel;
class AfView;
class GearView;
class HelpWindow;
class IndexStrip;
class MatrixView;
class ProfileView;
class QualityView;
class UpdateChecker;

// The window asks the engine and shows what comes back. No calculation lives here.
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    bool openCatalog(const QString& path);
    // A request from the file manager ("Add to Sillage") or from a second launch: come forward and, for folders, open
    // the indexing window with them. The catalog in use is kept; with none, the default one is created or opened.
    void handleRequest(const QStringList& folders);
    // Looks for a new release when the settings ask for it and it has not been done today.
    void startUpdateCheck();
    // At start-up, when the settings ask for it: the watched folders of the open catalog are read again in the background
    // (only what is new or changed). Nothing opens and nothing asks; the strip under the tabs shows the progress.
    void startAutoIndexUpdate();
    bool offerReread();

protected:
    void changeEvent(QEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private:
    void buildMenus();
    void retranslate();
    void refresh();
    void chooseCatalog();
    void newCatalog();
    void indexPhotos(const QStringList& folders = {});
    void runWatched(bool full);
    void updateEnabled();
    void updateView();
    void watchedFolders();
    void exportCsv();
    void exportPdf();
    void preferences();
    void contextRules();
    void openPreferences(bool contexts);
    void applyContextRules(const ContextRules& rules);
    void checkUpdates(bool manual);
    void updateRecentMenu();
    QIcon exitIcon() const;
    QString ensureCatalog();

    Engine engine_;
    std::vector<std::string> paths_;  // the file of each row of the engine's dataset
    QString catalog_;
    UpdateChecker* updater_ = nullptr;
    HelpWindow* help_ = nullptr;
    FilterPanel* filters_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    CountsView* counts_ = nullptr;
    MatrixView* matrix_ = nullptr;
    ProfileView* profile_ = nullptr;
    QualityView* quality_ = nullptr;
    ComparisonView* comparison_ = nullptr;
    QWidget* contextsTab_ = nullptr;
    ContextRulesEditor* rules_ = nullptr;
    QPushButton* applyRules_ = nullptr;
    FilesView* files_ = nullptr;
    GearView* gear_ = nullptr;
    AfView* af_ = nullptr;
    IndexStrip* strip_ = nullptr;
    QLabel* selection_ = nullptr;
    QToolButton* quitButton_ = nullptr;
    QMenu* fileMenu_ = nullptr;
    QMenu* recentMenu_ = nullptr;
    QMenu* indexMenu_ = nullptr;
    QMenu* viewMenu_ = nullptr;
    QMenu* settingsMenu_ = nullptr;
    QMenu* helpMenu_ = nullptr;
    QAction* newAction_ = nullptr;
    QAction* openAction_ = nullptr;
    QAction* updateIndexAction_ = nullptr;
    QAction* reindexAction_ = nullptr;
    QAction* indexAction_ = nullptr;
    QAction* tabActions_[9] = {};
    QAction* filtersAction_ = nullptr;
    QAction* resetFiltersAction_ = nullptr;
    QMenu* savedFiltersMenu_ = nullptr;
    QAction* showFolderAction_ = nullptr;
    QAction* exportAction_ = nullptr;
    QAction* exportPdfAction_ = nullptr;
    QAction* quitAction_ = nullptr;
    QAction* foldersAction_ = nullptr;
    QAction* contextsAction_ = nullptr;
    QAction* preferencesAction_ = nullptr;
    QAction* helpAction_ = nullptr;
    QAction* updatesAction_ = nullptr;
    QAction* aboutAction_ = nullptr;
};

}  // namespace sillage::app

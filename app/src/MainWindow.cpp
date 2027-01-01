// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "MainWindow.h"

#include <QAction>
#include <QApplication>
#include <QDate>
#include <QDesktopServices>
#include <QDir>
#include <QEvent>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QLabel>
#include <QLocale>
#include <QMenuBar>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QPolygonF>
#include <QSettings>
#include <QSplitter>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QActionGroup>
#include <QTabWidget>
#include <QTimer>
#include <QToolButton>
#include <QUrl>

#include "AboutDialog.h"
#include "CatalogLocation.h"
#include <QPushButton>

#include "ContextRulesEditor.h"
#include "ComparisonView.h"
#include "CountsView.h"
#include "CsvTable.h"
#include "FilesView.h"
#include "AfView.h"
#include "GearView.h"
#include "Labels.h"
#include "ProfileReport.h"
#include "FilterPanel.h"
#include "FoldersDialog.h"
#include "HelpWindow.h"
#include "IndexDialog.h"
#include "IndexStrip.h"
#include "MatrixView.h"
#include "PreferencesDialog.h"
#include "ProfileView.h"
#include "QualityView.h"
#include "UpdateChecker.h"
#include "VersionText.h"
#include "sillage/version.h"
#include "sillage/catalog.h"
#include "sillage/database.h"

namespace sillage::app {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    engine_.setContextRules(savedContextRules());  // the rules of the person apply to every catalog opened
    filters_ = new FilterPanel;
    counts_ = new CountsView;
    matrix_ = new MatrixView;
    profile_ = new ProfileView;
    quality_ = new QualityView;
    comparison_ = new ComparisonView;
    files_ = new FilesView;
    gear_ = new GearView;
    af_ = new AfView;
    tabs_ = new QTabWidget;
    // With the filters panel: the figures, then what they say of the practice, then the files and how complete they are.
    tabs_->addTab(counts_, QString());
    tabs_->addTab(matrix_, QString());
    tabs_->addTab(profile_, QString());
    tabs_->addTab(gear_, QString());
    tabs_->addTab(af_, QString());
    tabs_->addTab(files_, QString());
    tabs_->addTab(quality_, QString());
    // Last, the two tabs without the filters panel.
    tabs_->addTab(comparison_, QString());
    // The contexts from keywords, the same editor as the page of the settings.
    contextsTab_ = new QWidget;
    rules_ = new ContextRulesEditor(&engine_, engine_.contextRules());
    applyRules_ = new QPushButton;
    auto* rulesLayout = new QVBoxLayout(contextsTab_);
    rulesLayout->addWidget(rules_, 1);
    rulesLayout->addWidget(applyRules_, 0, Qt::AlignRight);
    tabs_->addTab(contextsTab_, QString());
    connect(applyRules_, &QPushButton::clicked, this, [this] {
        if (!rules_->validate()) return;
        saveContextRules(rules_->rules());
        applyContextRules(rules_->rules());
    });

    auto* split = new QSplitter;
    split->addWidget(filters_);
    split->addWidget(tabs_);
    split->setStretchFactor(1, 1);
    split->setSizes({260, 640});
    strip_ = new IndexStrip;
    auto* central = new QWidget;
    auto* column = new QVBoxLayout(central);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(0);
    column->addWidget(split, 1);
    column->addWidget(strip_);  // under every tab: what the indexing is doing is always in sight
    setCentralWidget(central);

    selection_ = new QLabel;
    statusBar()->addPermanentWidget(selection_);

    buildMenus();
    connect(filters_, &FilterPanel::changed, this, &MainWindow::refresh);
    connect(profile_, &ProfileView::filesRequested, this, [this](const QString& what, const Selection& rows) {
        files_->showOnly(&engine_, rows, &paths_, what);
        tabs_->setCurrentWidget(files_);
    });
    connect(strip_, &IndexStrip::updateRequested, this, [this] { runWatched(false); });
    connect(strip_, &IndexStrip::reindexRequested, this, [this] { runWatched(true); });
    connect(strip_, &IndexStrip::indexed, this, &MainWindow::openCatalog);  // what the pass wrote is shown as soon as it ends
    connect(strip_, &IndexStrip::runningChanged, this, [this] { updateEnabled(); });
    // The comparison has its own conditions for each group: the panel of the other tabs would mislead there.
    connect(tabs_, &QTabWidget::currentChanged, this, [this] { updateView(); });
    retranslate();
    updateEnabled();
    updateView();
    // The size and place the person left the window at come back at the next start; the first start uses a default.
    if (!restoreGeometry(QSettings().value(QStringLiteral("window/geometry")).toByteArray())) resize(1100, 650);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    strip_->cancelAndWait();  // the pass ends after the file in hand, so the catalog is never left in the middle of a write
    QSettings().setValue(QStringLiteral("window/geometry"), saveGeometry());
    QMainWindow::closeEvent(event);
}

// A door frame in the text color and a red arrow leaving it, drawn at 4x and scaled down: sharp at every screen
// density, and it follows the theme. The same sign as the exit button of the other programs of the family.
QIcon MainWindow::exitIcon() const {
    constexpr int px = 96;
    QPixmap pixmap(px, px);
    pixmap.fill(Qt::transparent);
    QPainter p(&pixmap);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(px / 24.0, px / 24.0);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(palette().color(QPalette::ButtonText), 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPolyline(QPolygonF({{10, 4}, {5, 4}, {5, 20}, {10, 20}}));
    p.setPen(QPen(QColor(0xe0, 0x4f, 0x45), 1.9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawLine(QPointF(10, 12), QPointF(20, 12));
    p.drawPolyline(QPolygonF({{16, 8}, {20, 12}, {16, 16}}));
    p.end();
    return QIcon(pixmap);
}

void MainWindow::buildMenus() {
    fileMenu_ = menuBar()->addMenu(QString());
    newAction_ = fileMenu_->addAction(QString(), QKeySequence::New, this, &MainWindow::newCatalog);
    openAction_ = fileMenu_->addAction(QString(), QKeySequence::Open, this, &MainWindow::chooseCatalog);
    recentMenu_ = fileMenu_->addMenu(QString());
    connect(recentMenu_, &QMenu::aboutToShow, this, &MainWindow::updateRecentMenu);
    fileMenu_->addSeparator();
    exportAction_ = fileMenu_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_E), this, &MainWindow::exportCsv);
    exportPdfAction_ = fileMenu_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_E), this, &MainWindow::exportPdf);
    showFolderAction_ = fileMenu_->addAction(QString(), this, [this] {
        if (!catalog_.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(catalog_).absolutePath()));
    });
    fileMenu_->addSeparator();
    quitAction_ = fileMenu_->addAction(QString(), QKeySequence::Quit, this, &QWidget::close);

    indexMenu_ = menuBar()->addMenu(QString());
    updateIndexAction_ = indexMenu_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_U), this, [this] { runWatched(false); });
    reindexAction_ = indexMenu_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_U), this, [this] { runWatched(true); });
    indexMenu_->addSeparator();
    indexAction_ = indexMenu_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_I), this, [this] { indexPhotos(); });
    foldersAction_ = indexMenu_->addAction(QString(), this, &MainWindow::watchedFolders);

    // The tabs by number, the panel of filters on and off, and a way back to every photo.
    viewMenu_ = menuBar()->addMenu(QString());
    auto* tabGroup = new QActionGroup(this);
    for (int i = 0; i < 9; ++i) {
        tabActions_[i] = viewMenu_->addAction(QString(), QKeySequence(Qt::CTRL | static_cast<Qt::Key>(Qt::Key_1 + i)), this, [this, i] { tabs_->setCurrentIndex(i); });
        tabActions_[i]->setCheckable(true);
        tabGroup->addAction(tabActions_[i]);
    }
    viewMenu_->addSeparator();
    filtersAction_ = viewMenu_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_F));
    filtersAction_->setCheckable(true);
    filtersAction_->setChecked(QSettings().value(QStringLiteral("view/filters"), true).toBool());
    connect(filtersAction_, &QAction::toggled, this, [this](bool on) {
        QSettings().setValue(QStringLiteral("view/filters"), on);
        updateView();
    });
    resetFiltersAction_ = viewMenu_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_R), filters_, &FilterPanel::reset);
    // The filters kept by name, listed when the menu opens so that one saved a moment ago is there.
    savedFiltersMenu_ = viewMenu_->addMenu(QString());
    connect(savedFiltersMenu_, &QMenu::aboutToShow, this, [this] {
        savedFiltersMenu_->clear();
        const QStringList names = FilterPanel::savedNames();
        for (const QString& name : names)
            savedFiltersMenu_->addAction(name, this, [this, name] { filters_->applySavedByName(name); });
        if (names.isEmpty()) savedFiltersMenu_->addAction(tr("No saved filter"))->setEnabled(false);
    });

    settingsMenu_ = menuBar()->addMenu(QString());
    contextsAction_ = settingsMenu_->addAction(QString(), this, &MainWindow::contextRules);
    preferencesAction_ = settingsMenu_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_Comma), this, &MainWindow::preferences);

    helpMenu_ = menuBar()->addMenu(QString());
    helpAction_ = helpMenu_->addAction(QString(), QKeySequence::HelpContents, this, [this] {
        if (!help_) help_ = new HelpWindow(this);
        help_->show();
        help_->raise();
        help_->activateWindow();
    });
    updatesAction_ = helpMenu_->addAction(QString(), this, [this] { checkUpdates(true); });
    helpMenu_->addSeparator();
    aboutAction_ = helpMenu_->addAction(QString(), this, [this] { AboutDialog(this).exec(); });

    // The exit button, top right of the menu bar: the icon alone (the tooltip names it), flat, and a red frame when the
    // pointer is over it.
    quitButton_ = new QToolButton(this);
    quitButton_->setAutoRaise(true);
    quitButton_->setIcon(exitIcon());
    quitButton_->setIconSize(QSize(18, 18));
    quitButton_->setToolButtonStyle(Qt::ToolButtonIconOnly);
    quitButton_->setCursor(Qt::PointingHandCursor);
    quitButton_->setStyleSheet(QStringLiteral(
        "QToolButton { border:1px solid transparent; border-radius:4px; padding:3px 6px; margin:2px 6px 2px 0; }"
        "QToolButton:hover { background:rgba(224,79,69,38); border-color:#e04f45; }"
        "QToolButton:pressed { background:rgba(224,79,69,80); }"));
    connect(quitButton_, &QToolButton::clicked, this, &QWidget::close);
    menuBar()->setCornerWidget(quitButton_, Qt::TopRightCorner);
}

void MainWindow::retranslate() {
    setWindowTitle(titleWithVersion(QString::fromLatin1(sillage::version()), QString::fromLatin1(sillage::build())));
    fileMenu_->setTitle(tr("&File"));
    newAction_->setText(tr("&New catalog..."));
    openAction_->setText(tr("&Open catalog..."));
    recentMenu_->setTitle(tr("Open &recent"));
    exportAction_->setText(tr("&Export the table as CSV..."));
    exportAction_->setToolTip(tr("The table of the tab shown (the profile is a page, not a table). The format, international or French, is chosen in the settings."));
    exportPdfAction_->setText(tr("Export the &profile as PDF..."));
    exportPdfAction_->setToolTip(tr("The profile page as a report to read or to print."));
    showFolderAction_->setText(tr("Show the catalog in its &folder"));
    quitAction_->setText(tr("&Quit"));
    indexMenu_->setTitle(tr("&Index"));
    updateIndexAction_->setText(tr("&Update the index"));
    reindexAction_->setText(tr("&Reindex everything"));
    indexAction_->setText(tr("&Add and index folders..."));
    foldersAction_->setText(tr("&Watched folders..."));
    viewMenu_->setTitle(tr("&View"));
    tabActions_[0]->setText(tr("&Counts"));
    tabActions_[1]->setText(tr("C&ross table"));
    tabActions_[2]->setText(tr("&Profile"));
    tabActions_[3]->setText(tr("&Gear"));
    tabActions_[4]->setText(tr("Foc&us points"));
    tabActions_[5]->setText(tr("Fil&es"));
    tabActions_[6]->setText(tr("&Data quality"));
    tabActions_[7]->setText(tr("Co&mparison"));
    tabActions_[8]->setText(tr("Con&texts"));
    filtersAction_->setText(tr("&Filters panel"));
    resetFiltersAction_->setText(tr("Reset the f&ilters"));
    savedFiltersMenu_->setTitle(tr("Sa&ved filters"));
    settingsMenu_->setTitle(tr("&Settings"));
    contextsAction_->setText(tr("&Contexts from keywords..."));
    preferencesAction_->setText(tr("&Settings..."));
    helpMenu_->setTitle(tr("&Help"));
    helpAction_->setText(tr("&Help"));
    updatesAction_->setText(tr("Check for &updates..."));
    aboutAction_->setText(tr("&About Sillage"));
    quitButton_->setToolTip(tr("Quit Sillage"));
    tabs_->setTabText(tabs_->indexOf(counts_), tr("Counts"));
    tabs_->setTabText(tabs_->indexOf(matrix_), tr("Cross table"));
    tabs_->setTabText(tabs_->indexOf(profile_), tr("Profile"));
    tabs_->setTabText(tabs_->indexOf(contextsTab_), tr("Contexts"));
    applyRules_->setText(tr("Apply"));
    tabs_->setTabText(tabs_->indexOf(gear_), tr("Gear"));
    tabs_->setTabText(tabs_->indexOf(af_), tr("Focus points"));
    tabs_->setTabText(tabs_->indexOf(quality_), tr("Data quality"));
    tabs_->setTabText(tabs_->indexOf(files_), tr("Files"));
    tabs_->setTabText(tabs_->indexOf(comparison_), tr("Comparison"));
    if (!engine_.dataset()) statusBar()->showMessage(tr("No catalog open: File, New catalog, or Open catalog."));
    refresh();
}

void MainWindow::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && fileMenu_) retranslate();
    // The icon is drawn in the text color: draw it again when the theme changes.
    if (quitButton_ && (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange)) quitButton_->setIcon(exitIcon());
    QMainWindow::changeEvent(event);
}

void MainWindow::updateRecentMenu() {
    recentMenu_->clear();
    const QStringList recent = recentCatalogs();
    for (const QString& path : recent) {
        recentMenu_->addAction(QDir::toNativeSeparators(path), this, [this, path] { openCatalog(path); });
    }
    recentMenu_->setEnabled(!recent.isEmpty());
}

void MainWindow::chooseCatalog() {
    const QString start = catalog_.isEmpty() ? catalogDirectory() : QFileInfo(catalog_).absolutePath();
    const QString path = QFileDialog::getOpenFileName(this, tr("Open a catalog"), start, tr("Catalogs (*.db *.sqlite);;All files (*)"));
    if (!path.isEmpty()) openCatalog(path);
}

// A new catalog is an empty file in the catalog folder or wherever the person says. It never replaces a catalog: a name
// that already exists is opened, so nothing is wiped by a mistake (there is no "reset": a catalog is only ever added to).
void MainWindow::newCatalog() {
    QDir().mkpath(catalogDirectory());
    const QString path = QFileDialog::getSaveFileName(this, tr("New catalog"), defaultCatalogPath(), tr("Catalogs (*.db *.sqlite);;All files (*)"),
                                                      nullptr, QFileDialog::DontConfirmOverwrite);
    if (path.isEmpty()) return;
    if (QFileInfo::exists(path)) {
        QMessageBox::information(this, tr("New catalog"), tr("This catalog already exists. It is opened, and nothing is erased."));
        openCatalog(path);
        return;
    }
    std::string error;
    auto db = Database::open(path.toStdString(), Database::Mode::ReadWrite, &error);
    if (!db || !db->migrate(&error)) {
        QMessageBox::warning(this, tr("New catalog"), QString::fromStdString(error));
        return;
    }
    db.reset();
    if (openCatalog(path)) indexPhotos();  // an empty catalog is of no use: offer the folders right away
}

// The catalog a request from outside works on: the one open, else the default one (opened if it exists, created if not).
QString MainWindow::ensureCatalog() {
    if (!catalog_.isEmpty()) return catalog_;
    const QString path = defaultCatalogPath();
    if (!QFileInfo::exists(path)) {
        QDir().mkpath(QFileInfo(path).absolutePath());
        std::string error;
        auto db = Database::open(path.toStdString(), Database::Mode::ReadWrite, &error);
        if (!db || !db->migrate(&error)) {
            QMessageBox::warning(this, tr("New catalog"), QString::fromStdString(error));
            return QString();
        }
    }
    return openCatalog(path) ? path : QString();
}

void MainWindow::handleRequest(const QStringList& folders) {
    setWindowState((windowState() & ~Qt::WindowMinimized) | Qt::WindowActive);
    show();
    raise();
    activateWindow();
    if (!folders.isEmpty() && !ensureCatalog().isEmpty()) indexPhotos(folders);
}

namespace {
// Whether the catalog already watches a folder: the update has something to read only then.
bool hasWatchedFolders(const QString& catalogPath) {
    std::string error;
    auto db = Database::open(QDir::cleanPath(catalogPath).toStdString(), Database::Mode::ReadOnly, &error);
    return db && !Catalog(*db).activeFolders().empty();
}
}  // namespace

void MainWindow::indexPhotos(const QStringList& folders) {
    if (strip_->running()) {
        QMessageBox::information(this, tr("Index photos"), tr("An indexing pass is already running: wait for it to end, or stop it."));
        return;
    }
    const QString start = catalog_.isEmpty() ? defaultCatalogPath() : catalog_;
    IndexDialog dialog(start, this);
    dialog.addFolders(folders);
    if (dialog.exec() == QDialog::Accepted) strip_->start(dialog.request());
}

// The watched folders of the open catalog, read again: only what is new or changed, or every photo. With no catalog or
// no watched folder there is nothing to read yet, so the window that chooses the folders opens instead.
void MainWindow::runWatched(bool full) {
    if (strip_->running()) return;
    if (catalog_.isEmpty() || !hasWatchedFolders(catalog_)) {
        indexPhotos();
        return;
    }
    if (full && QMessageBox::question(this, tr("Reindex everything"),
                                      tr("Every photo of the watched folders will be read again. This can take a long time. Continue?")) != QMessageBox::Yes) {
        return;
    }
    IndexRequest request = savedIndexRequest(catalog_);
    request.full = full;
    strip_->start(request);
}

// What the menus offer depends on the state: a pass in progress, a catalog open or not.
void MainWindow::updateEnabled() {
    const bool idle = !strip_->running();
    const bool open = !catalog_.isEmpty();
    updateIndexAction_->setEnabled(idle);
    reindexAction_->setEnabled(idle);
    indexAction_->setEnabled(idle);
    foldersAction_->setEnabled(open && idle);
    contextsAction_->setEnabled(open);
    showFolderAction_->setEnabled(open);
    // The profile is a page of figures and sentences, not a table: nothing to export there.
    exportAction_->setEnabled(open && tabs_->currentWidget() != profile_ && tabs_->currentWidget() != contextsTab_);
    exportPdfAction_->setEnabled(open && tabs_->currentWidget() == profile_);
    resetFiltersAction_->setEnabled(open);
    savedFiltersMenu_->setEnabled(open);
}

// The menu View follows the tab shown; the comparison has its own conditions for each group, so the panel of the
// other tabs would mislead there.
void MainWindow::updateView() {
    const int tab = tabs_->currentIndex();
    const bool noFilters = tab == tabs_->indexOf(comparison_) || tab == tabs_->indexOf(contextsTab_);
    if (tab >= 0 && tab < 9) tabActions_[tab]->setChecked(true);
    updateEnabled();
    filtersAction_->setEnabled(!noFilters);
    filters_->setVisible(!noFilters && filtersAction_->isChecked());
}

// The table of the tab shown, as a file a spreadsheet opens.
void MainWindow::exportCsv() {
    CsvTable table;
    QString name;
    QWidget* tab = tabs_->currentWidget();
    if (tab == counts_) table = counts_->exportTable(), name = QStringLiteral("counts");
    else if (tab == matrix_) table = matrix_->exportTable(), name = QStringLiteral("cross-table");
    else if (tab == quality_) table = quality_->exportTable(), name = QStringLiteral("data-quality");
    else if (tab == comparison_) table = comparison_->exportTable(), name = QStringLiteral("comparison");
    else if (tab == af_) table = af_->exportTable(), name = QStringLiteral("focus-points");
    else if (tab == gear_) table = gear_->exportTable(), name = QStringLiteral("gear");
    else if (tab == files_) table = files_->exportTable(), name = QStringLiteral("files");
    if (table.size() < 2) {
        QMessageBox::information(this, tr("Export"), tr("There is nothing to export in this tab."));
        return;
    }
    const QString start = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + QStringLiteral("/sillage-") + name + QStringLiteral(".csv");
    const QString path = QFileDialog::getSaveFileName(this, tr("Export the table"), start, tr("CSV files (*.csv)"));
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate) || file.write(csvBytes(table, csvFormat())) < 0) {
        QMessageBox::warning(this, tr("Export"), tr("The file could not be written: %1").arg(file.errorString()));
        return;
    }
    statusBar()->showMessage(tr("Exported: %1").arg(QDir::toNativeSeparators(path)));
}

// The profile page as a report: the same figures and charts, laid out on A4 pages.
void MainWindow::exportPdf() {
    const QVector<ReportBlock> blocks = profile_->reportBlocks();
    if (blocks.size() < 3) {
        QMessageBox::information(this, tr("Export"), tr("There is nothing to export in this tab."));
        return;
    }
    const QString name = QFileInfo(catalog_).completeBaseName();
    const QString start = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + QStringLiteral("/sillage-profile.pdf");
    const QString path = QFileDialog::getSaveFileName(this, tr("Export the profile"), start, tr("PDF files (*.pdf)"));
    if (path.isEmpty()) return;
    ReportInfo info;
    info.title = tr("Profile");
    info.catalog = name;
    const QString scope = filterText(filters_->filter());
    info.scope = scope.isEmpty() ? tr("All the photos of the catalog") : tr("Photos kept: %1").arg(scope);
    info.date = QLocale().toString(QDate::currentDate(), QLocale::LongFormat);
    info.program = QStringLiteral("Sillage ") + QString::fromLatin1(sillage::version());
    info.pageFormat = tr("Page %1 of %2");
    QString error;
    if (writeProfilePdf(path, info, blocks, &error) == 0) {
        QMessageBox::warning(this, tr("Export"), tr("The file could not be written: %1").arg(error));
        return;
    }
    statusBar()->showMessage(tr("Exported: %1").arg(QDir::toNativeSeparators(path)));
}

void MainWindow::watchedFolders() {
    if (catalog_.isEmpty()) {
        QMessageBox::information(this, tr("Watched folders"), tr("Open a catalog first: the folders belong to a catalog."));
        return;
    }
    FoldersDialog dialog(catalog_, this);
    bool addFolders = false;
    connect(&dialog, &FoldersDialog::changed, this, [this] { openCatalog(catalog_); });
    connect(&dialog, &FoldersDialog::addRequested, this, [&] {
        addFolders = true;
        dialog.accept();
    });
    dialog.exec();
    if (addFolders) indexPhotos();  // after this window is gone, so two windows are never stacked
}

void MainWindow::preferences() { openPreferences(false); }

// "Contexts from keywords" is a page of the settings: the same window, opened on that tab.
void MainWindow::contextRules() { openPreferences(true); }

// The rules that give the context from the keywords are kept by the settings window; when they changed, they are handed to the
// engine, which then answers every tab with the new contexts.
void MainWindow::openPreferences(bool contexts) {
    PreferencesDialog dialog(this, {}, &engine_);
    if (contexts) dialog.showContexts();
    connect(&dialog, &PreferencesDialog::checkNowRequested, this, [this] { checkUpdates(true); });
    if (dialog.exec() != QDialog::Accepted || !dialog.contextRulesChanged()) return;
    rules_->setRules(dialog.contextRules());
    applyContextRules(dialog.contextRules());
}

void MainWindow::applyContextRules(const ContextRules& rules) {
    engine_.setContextRules(rules);
    filters_->setEngine(&engine_);
    comparison_->show(&engine_);
    refresh();
}

// A catalog read by a version that kept fewer details of the photos: once per catalog and level, after the person's yes.
// The answer is kept either way, so the question is not asked at every launch; the menu (Index, Reindex everything) stays.
bool MainWindow::offerReread() {
    if (strip_->running() || catalog_.isEmpty() || !hasWatchedFolders(catalog_)) return false;
    std::string error;
    auto db = Database::open(catalog_.toStdString(), Database::Mode::ReadOnly, &error);
    if (!db || !Catalog(*db).needsReread()) return false;
    QVariantMap asked = QSettings().value(QStringLiteral("rereadAsked")).toMap();
    if (asked.value(catalog_).toInt() >= kReadLevel) return false;
    asked[catalog_] = kReadLevel;
    QSettings().setValue(QStringLiteral("rereadAsked"), asked);
    if (QMessageBox::question(this, tr("Read the photos again"),
                              tr("This catalog was read by an older version of Sillage, which kept fewer details of the photos. "
                                 "Read every photo again so that this version can use them? It can take a long time, and you can "
                                 "keep working. Otherwise, Index, Reindex everything does it whenever you like.")) != QMessageBox::Yes)
        return false;
    IndexRequest request = savedIndexRequest(catalog_);
    request.full = true;
    strip_->start(request);
    return true;
}

void MainWindow::startAutoIndexUpdate() {
    if (offerReread()) return;
    if (!autoIndexUpdate() || strip_->running() || catalog_.isEmpty() || !hasWatchedFolders(catalog_)) return;
    strip_->start(savedIndexRequest(catalog_));
}

void MainWindow::startUpdateCheck() {
    const UpdateSettings settings = updateSettings();
    if (updateCheckDue(settings, QDate::currentDate().toString(Qt::ISODate))) checkUpdates(false);
}

// `manual`: the person asked, so the answer is always given. At start-up it speaks only when there is something new.
void MainWindow::checkUpdates(bool manual) {
    if (updater_) return;  // one at a time
    updater_ = new UpdateChecker(this);
    connect(updater_, &UpdateChecker::finished, this, [this, manual](bool ok, const QString& version, const QString& url, const QString& notes, const QString& error, const UpdateFile& file) {
        updater_->deleteLater();
        updater_ = nullptr;
        if (ok) {
            UpdateSettings settings = updateSettings();
            settings.lastCheck = QDate::currentDate().toString(Qt::ISODate);  // a failure is tried again at the next start
            saveUpdateSettings(settings);
        }
        reportUpdate(this, ok, version, url, notes, error, file, manual);
    });
    updater_->check(updateSettings().prereleases);
}

bool MainWindow::openCatalog(const QString& path) {
    std::string error;
    auto db = Database::open(path.toStdString(), Database::Mode::ReadOnly, &error);
    if (!db) {
        QMessageBox::warning(this, tr("Open a catalog"), QString::fromStdString(error));
        return false;
    }
    const LoadResult loaded = loadDataset(*db);
    if (!loaded.dataset) {
        QMessageBox::warning(this, tr("Open a catalog"), QString::fromStdString(loaded.error));
        return false;
    }
    paths_ = loaded.paths;
    engine_.load(loaded.dataset);
    setCameraMakes(*loaded.dataset);
    catalog_ = path;
    rules_->setCatalog(engine_);  // its keywords are the ones offered; the rules being written stay
    QSettings().setValue(QStringLiteral("lastCatalog"), path);
    rememberCatalog(path);
    updateEnabled();
    statusBar()->showMessage(QDir::toNativeSeparators(path));
    filters_->setEngine(&engine_);  // lists what the new catalog holds
    comparison_->show(&engine_);
    refresh();
    return true;
}

void MainWindow::refresh() {
    const Filter filter = filters_->filter();
    counts_->show(&engine_, filter);
    matrix_->show(&engine_, filter);
    profile_->show(&engine_, filter);
    gear_->show(&engine_, filter);
    af_->show(&engine_, filter);
    quality_->show(&engine_, filter);
    files_->show(&engine_, filter, &paths_);

    if (!engine_.dataset()) {
        selection_->clear();
        return;
    }
    const QLocale locale;
    const auto chosen = engine_.count(filter, Dim::Year).total;
    const auto all = engine_.count(Filter{}, Dim::Year).total;
    selection_->setText(tr("%1 of %2 photos selected").arg(locale.toString(static_cast<qulonglong>(chosen)), locale.toString(static_cast<qulonglong>(all))));
}

}  // namespace sillage::app

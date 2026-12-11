// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "MainWindow.h"

#include <QAction>
#include <QApplication>
#include <QDate>
#include <QDesktopServices>
#include <QDir>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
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
#include <QTabWidget>
#include <QTimer>
#include <QToolButton>
#include <QUrl>

#include "AboutDialog.h"
#include "CatalogLocation.h"
#include "ComparisonView.h"
#include "CountsView.h"
#include "FilterPanel.h"
#include "FoldersDialog.h"
#include "HelpWindow.h"
#include "IndexDialog.h"
#include "MatrixView.h"
#include "PreferencesDialog.h"
#include "QualityView.h"
#include "UpdateChecker.h"
#include "sillage/database.h"

namespace sillage::app {

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    filters_ = new FilterPanel;
    counts_ = new CountsView;
    matrix_ = new MatrixView;
    quality_ = new QualityView;
    comparison_ = new ComparisonView;
    tabs_ = new QTabWidget;
    tabs_->addTab(counts_, QString());
    tabs_->addTab(matrix_, QString());
    tabs_->addTab(quality_, QString());
    tabs_->addTab(comparison_, QString());

    auto* split = new QSplitter;
    split->addWidget(filters_);
    split->addWidget(tabs_);
    split->setStretchFactor(1, 1);
    split->setSizes({260, 640});
    setCentralWidget(split);

    selection_ = new QLabel;
    statusBar()->addPermanentWidget(selection_);

    buildMenus();
    connect(filters_, &FilterPanel::changed, this, &MainWindow::refresh);
    // The comparison has its own conditions for each group: the panel of the other tabs would mislead there.
    connect(tabs_, &QTabWidget::currentChanged, this, [this](int tab) { filters_->setVisible(tab != tabs_->indexOf(comparison_)); });
    retranslate();
    // The size and place the person left the window at come back at the next start; the first start uses a default.
    if (!restoreGeometry(QSettings().value(QStringLiteral("window/geometry")).toByteArray())) resize(1100, 650);
}

void MainWindow::closeEvent(QCloseEvent* event) {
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
    indexAction_ = fileMenu_->addAction(QString(), QKeySequence(Qt::CTRL | Qt::Key_I), this, [this] { indexPhotos(); });
    showFolderAction_ = fileMenu_->addAction(QString(), this, [this] {
        if (!catalog_.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(catalog_).absolutePath()));
    });
    fileMenu_->addSeparator();
    quitAction_ = fileMenu_->addAction(QString(), QKeySequence::Quit, this, &QWidget::close);

    settingsMenu_ = menuBar()->addMenu(QString());
    foldersAction_ = settingsMenu_->addAction(QString(), this, &MainWindow::watchedFolders);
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
    setWindowTitle(QStringLiteral("Sillage"));
    fileMenu_->setTitle(tr("&File"));
    newAction_->setText(tr("&New catalog..."));
    openAction_->setText(tr("&Open catalog..."));
    recentMenu_->setTitle(tr("Open &recent"));
    indexAction_->setText(tr("&Index photos..."));
    showFolderAction_->setText(tr("Show the catalog in its &folder"));
    quitAction_->setText(tr("&Quit"));
    settingsMenu_->setTitle(tr("&Settings"));
    foldersAction_->setText(tr("&Watched folders..."));
    preferencesAction_->setText(tr("&Settings..."));
    helpMenu_->setTitle(tr("&Help"));
    helpAction_->setText(tr("&Help"));
    updatesAction_->setText(tr("Check for &updates..."));
    aboutAction_->setText(tr("&About Sillage"));
    quitButton_->setToolTip(tr("Quit Sillage"));
    tabs_->setTabText(0, tr("Counts"));
    tabs_->setTabText(1, tr("Cross table"));
    tabs_->setTabText(2, tr("Data quality"));
    tabs_->setTabText(3, tr("Comparison"));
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

void MainWindow::indexPhotos(const QStringList& folders) {
    const QString start = catalog_.isEmpty() ? defaultCatalogPath() : catalog_;
    IndexDialog dialog(start, this);
    dialog.addFolders(folders);
    // What the pass wrote is shown as soon as it ends, even when the window stays open for the next one.
    connect(&dialog, &IndexDialog::indexed, this, &MainWindow::openCatalog);
    dialog.exec();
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

void MainWindow::preferences() {
    PreferencesDialog dialog(this);
    connect(&dialog, &PreferencesDialog::checkNowRequested, this, [this] { checkUpdates(true); });
    dialog.exec();
}

void MainWindow::startUpdateCheck() {
    const UpdateSettings settings = updateSettings();
    if (updateCheckDue(settings, QDate::currentDate().toString(Qt::ISODate))) checkUpdates(false);
}

// `manual`: the person asked, so the answer is always given. At start-up it speaks only when there is something new.
void MainWindow::checkUpdates(bool manual) {
    if (updater_) return;  // one at a time
    updater_ = new UpdateChecker(this);
    connect(updater_, &UpdateChecker::finished, this, [this, manual](bool ok, const QString& version, const QString& url, const QString& notes, const QString& error) {
        updater_->deleteLater();
        updater_ = nullptr;
        if (ok) {
            UpdateSettings settings = updateSettings();
            settings.lastCheck = QDate::currentDate().toString(Qt::ISODate);  // a failure is tried again at the next start
            saveUpdateSettings(settings);
        }
        reportUpdate(this, ok, version, url, notes, error, manual);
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
    engine_.load(loaded.dataset);
    catalog_ = path;
    QSettings().setValue(QStringLiteral("lastCatalog"), path);
    rememberCatalog(path);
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
    quality_->show(&engine_, filter);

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

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "FilesView.h"

#include <QAbstractTableModel>
#include <QAction>
#include <QClipboard>
#include <QDate>
#include <QDesktopServices>
#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QMenu>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QTableView>
#include <QTime>
#include <QUrl>
#include <QVBoxLayout>

#include "Labels.h"

namespace sillage::app {

namespace {
enum Column { Name, Folder, Date, Camera, Lens, Latitude, Longitude, ColumnCount };

// Wall-clock seconds as the dataset keeps them: no time zone is applied, and the text sorts like the time.
QString dateText(std::int64_t seconds) {
    std::int64_t day = seconds / 86400, rest = seconds % 86400;
    if (rest < 0) --day, rest += 86400;
    return QDate::fromJulianDay(2440588 + day).toString(Qt::ISODate) + QLatin1Char(' ') +
           QTime::fromMSecsSinceStartOfDay(static_cast<int>(rest) * 1000).toString(QStringLiteral("HH:mm"));
}

// Decimal degrees with a point in every language, as a map or a GIS program reads them.
QString degrees(const sillage::Column<double>& column, std::size_t i) {
    return column.known(i) ? QString::number(column.value(i), 'f', 6) : QString();
}
}  // namespace

// Reads the dataset and the paths where they are: a list of 30 000 files costs no copy of them.
class FilesModel : public QAbstractTableModel {
public:
    using QAbstractTableModel::QAbstractTableModel;

    void set(DatasetPtr data, Selection rows, const std::vector<std::string>* paths) {
        beginResetModel();
        data_ = std::move(data);
        rows_ = std::move(rows);
        paths_ = paths;
        endResetModel();
    }
    QString path(int row) const {
        const std::size_t i = rows_[static_cast<std::size_t>(row)];
        return paths_ && i < paths_->size() ? QDir::toNativeSeparators(QString::fromStdString((*paths_)[i])) : QString();
    }
    int rowCount(const QModelIndex& parent = {}) const override { return parent.isValid() ? 0 : static_cast<int>(rows_.size()); }
    int columnCount(const QModelIndex& parent = {}) const override { return parent.isValid() ? 0 : ColumnCount; }
    QVariant data(const QModelIndex& index, int role) const override {
        if (!index.isValid() || (role != Qt::DisplayRole && role != Qt::ToolTipRole && role != Qt::UserRole)) return {};
        if (role == Qt::ToolTipRole) return path(index.row());
        const std::size_t i = rows_[static_cast<std::size_t>(index.row())];
        const QString p = path(index.row());
        const qsizetype slash = p.lastIndexOf(QDir::separator());
        // The sort order: a position sorts as a number (west of Greenwich is negative), the rest as its text.
        if (role == Qt::UserRole && index.column() >= Latitude) {
            const sillage::Column<double>& c = index.column() == Latitude ? data_->latitude : data_->longitude;
            return c.known(i) ? QVariant(c.value(i)) : QVariant();
        }
        switch (index.column()) {
            case Name: return p.mid(slash + 1);
            case Folder: return p.left(slash);
            case Date: return data_->takenAt.known(i) ? dateText(data_->takenAt.value(i)) : QString();
            case Camera: return data_->camera.known(i) ? cameraLabel(data_->camera.text(i)) : QString();
            case Lens: return data_->lens.known(i) ? QString::fromStdString(data_->lens.text(i)) : QString();
            case Latitude: return degrees(data_->latitude, i);
            case Longitude: return degrees(data_->longitude, i);
        }
        return {};
    }
    QVariant headerData(int section, Qt::Orientation orientation, int role) const override {
        if (orientation != Qt::Horizontal || role != Qt::DisplayRole) return QAbstractTableModel::headerData(section, orientation, role);
        const QString titles[] = {FilesView::tr("Name"), FilesView::tr("Folder"), FilesView::tr("Date"), FilesView::tr("Camera"), FilesView::tr("Lens"),
                                  FilesView::tr("Latitude"), FilesView::tr("Longitude")};
        return titles[section];
    }
    void retranslate() { emit headerDataChanged(Qt::Horizontal, 0, ColumnCount - 1); }

private:
    DatasetPtr data_;
    Selection rows_;
    const std::vector<std::string>* paths_ = nullptr;
};

void revealInFileManager(const QString& path) {
#if defined(Q_OS_WIN)
    // Explorer wants the quotes around the path only, which the usual quoting of arguments does not give.
    QProcess explorer;
    explorer.setProgram(QStringLiteral("explorer.exe"));
    explorer.setNativeArguments(QStringLiteral("/select,\"%1\"").arg(QDir::toNativeSeparators(path)));
    explorer.startDetached();
#elif defined(Q_OS_MACOS)
    QProcess::startDetached(QStringLiteral("open"), {QStringLiteral("-R"), path});
#else
    // The file managers of Linux answer this call on the session bus. dbus-send reads a comma as a separator of the list.
    QByteArray url = QUrl::fromLocalFile(path).toEncoded();
    url.replace(",", "%2C");
    const int status = QProcess::execute(QStringLiteral("dbus-send"),
        {QStringLiteral("--session"), QStringLiteral("--print-reply"), QStringLiteral("--reply-timeout=3000"),
         QStringLiteral("--dest=org.freedesktop.FileManager1"), QStringLiteral("/org/freedesktop/FileManager1"),
         QStringLiteral("org.freedesktop.FileManager1.ShowItems"), QStringLiteral("array:string:") + QString::fromLatin1(url),
         QStringLiteral("string:")});
    if (status != 0) QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
#endif
}

FilesView::FilesView(QWidget* parent) : QWidget(parent) {
    model_ = new FilesModel(this);
    sorted_ = new QSortFilterProxyModel(this);
    sorted_->setSourceModel(model_);
    sorted_->setSortCaseSensitivity(Qt::CaseInsensitive);
    sorted_->setSortRole(Qt::UserRole);
    caption_ = new QLabel;
    table_ = new QTableView;
    table_->setModel(sorted_);
    table_->setSortingEnabled(true);
    table_->sortByColumn(-1, Qt::AscendingOrder);  // the order of the dataset (by date) until a header is clicked
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setContextMenuPolicy(Qt::CustomContextMenu);
    table_->setWordWrap(false);
    table_->verticalHeader()->hide();
    table_->horizontalHeader()->setStretchLastSection(true);
    const int widths[] = {290, 230, 130, 140, 220, 90};
    for (int i = 0; i < 6; ++i) table_->setColumnWidth(i, widths[i]);
    auto* layout = new QVBoxLayout(this);
    auto* top = new QHBoxLayout;
    all_ = new QPushButton;
    all_->hide();
    top->addWidget(caption_, 1);
    top->addWidget(all_);
    connect(all_, &QPushButton::clicked, this, [this] { show(engine_, filter_, paths_); });
    layout->addLayout(top);
    layout->addWidget(table_, 1);

    connect(table_, &QTableView::activated, this, &FilesView::openLocation);  // double click or Enter
    connect(table_, &QWidget::customContextMenuRequested, this, [this](const QPoint& at) {
        const QModelIndex index = table_->indexAt(at);
        if (!index.isValid()) return;
        table_->selectRow(index.row());
        QMenu menu(this);
        menu.addAction(tr("Open the file location"), this, [this, index] { openLocation(index); });
        menu.addAction(tr("Copy the path"), this, [this, index] { QGuiApplication::clipboard()->setText(pathAt(index)); });
        menu.exec(table_->viewport()->mapToGlobal(at));
    });
    retranslate();
}

void FilesView::show(const Engine* engine, const Filter& filter, const std::vector<std::string>* paths) {
    engine_ = engine;
    filter_ = filter;
    paths_ = paths;
    what_.clear();
    all_->hide();
    const DatasetPtr photos = engine ? engine->dataset() : nullptr;
    model_->set(photos, photos ? select(*photos, filter) : Selection{}, paths);
    retranslate();
}

void FilesView::showOnly(const Engine* engine, const Selection& rows, const std::vector<std::string>* paths, const QString& what) {
    what_ = what;
    all_->show();
    model_->set(engine->dataset(), rows, paths);
    retranslate();
}

QString FilesView::pathAt(const QModelIndex& index) const { return model_->path(sorted_->mapToSource(index).row()); }

void FilesView::openLocation(const QModelIndex& index) {
    const QString path = pathAt(index);
    if (path.isEmpty()) return;
    if (!QFileInfo::exists(path)) {
        QMessageBox::information(this, tr("Open the file location"),
                                 tr("This file is not there:\n%1\n\nIts disk or network share may not be connected, or it was moved since the last indexing.").arg(path));
        return;
    }
    revealInFileManager(path);
}

CsvTable FilesView::exportTable() const {
    CsvTable table;
    for (int row = -1; row < sorted_->rowCount(); ++row) {
        CsvTable::value_type line;
        for (int column = 0; column < ColumnCount; ++column)
            line << (row < 0 ? sorted_->headerData(column, Qt::Horizontal) : sorted_->index(row, column).data()).toString();
        table << line;
    }
    return table;
}

void FilesView::retranslate() {
    model_->retranslate();
    all_->setText(tr("Show all the filtered files"));
    const QString files = QLocale().toString(model_->rowCount());
    caption_->setText(what_.isEmpty() ? tr("%1 files. Double-click a file to open its location, right-click to copy its path.").arg(files)
                                      : tr("Profile, %1: %2 shots (a RAW and its JPEG count as one, the RAW is listed).").arg(what_, files));
    caption_->setWordWrap(true);
}

void FilesView::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && caption_) retranslate();
    QWidget::changeEvent(event);
}

}  // namespace sillage::app

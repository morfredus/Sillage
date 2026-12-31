// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "AfView.h"

#include <algorithm>

#include <QCheckBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QPainter>
#include <QSettings>
#include <QTableWidget>
#include <QVBoxLayout>

namespace sillage::app {

namespace {

QString whole(std::size_t n) { return QLocale().toString(static_cast<qulonglong>(n)); }

QString percent(double share, int decimals = 0) { return QLocale().toString(100.0 * share, 'f', decimals) + QLocale().percent(); }

QTableWidget* table(int columns) {
    auto* t = new QTableWidget(0, columns);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->verticalHeader()->setVisible(false);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->setMinimumHeight(80);
    return t;
}

void fill(QTableWidget* t, int row, const QStringList& cells) {
    for (int c = 0; c < cells.size(); ++c) {
        auto* item = new QTableWidgetItem(cells[c]);
        if (c > 0) item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        t->setItem(row, c, item);
    }
}

}  // namespace

AfFrame::AfFrame(bool portrait, QWidget* parent) : QWidget(parent), portrait_(portrait) { setMinimumSize(portrait ? 120 : 270, 180); }

void AfFrame::set(const AfGrid& grid) {
    grid_ = grid;
    // The same figures as the drawing, for those who cannot see it: the centre cell and the most used one.
    const auto most = std::max_element(grid.cells.begin(), grid.cells.end());
    const std::size_t at = static_cast<std::size_t>(most - grid.cells.begin());
    setAccessibleDescription(grid.shots == 0 ? tr("No photo")
                                             : tr("Most used cell: column %1, row %2, %3")
                                                   .arg(at % kAfColumns + 1)
                                                   .arg(at / kAfColumns + 1)
                                                   .arg(percent(static_cast<double>(*most) / static_cast<double>(grid.shots))));
    update();
}

void AfFrame::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    const double ratio = portrait_ ? 2.0 / 3.0 : 3.0 / 2.0;
    double w = width() - 2, h = w / ratio;
    if (h > height() - 2) {
        h = height() - 2;
        w = h * ratio;
    }
    const QRectF frame((width() - w) / 2.0, 1, w, h);
    const double cw = w / kAfColumns, ch = h / kAfRows;
    const std::size_t most = *std::max_element(grid_.cells.begin(), grid_.cells.end());
    const QColor accent = palette().color(QPalette::Highlight);
    QFont small = font();
    small.setPointSizeF(std::max(6.0, font().pointSizeF() * 0.8));
    painter.setFont(small);
    painter.fillRect(frame, palette().color(QPalette::Base));
    for (int row = 0; row < kAfRows; ++row)
        for (int column = 0; column < kAfColumns; ++column) {
            const std::size_t n = grid_.cells[static_cast<std::size_t>(row * kAfColumns + column)];
            const QRectF cell(frame.left() + column * cw, frame.top() + row * ch, cw, ch);
            if (n > 0) {
                QColor fill = accent;
                const double weight = static_cast<double>(n) / static_cast<double>(most);
                fill.setAlphaF(static_cast<float>(0.2 + 0.8 * weight));
                painter.fillRect(cell, fill);
                const double share = static_cast<double>(n) / static_cast<double>(grid_.shots);
                painter.setPen(palette().color(weight > 0.5 ? QPalette::HighlightedText : QPalette::Text));
                painter.drawText(cell, Qt::AlignCenter, share < 0.01 ? QStringLiteral("<") + percent(0.01) : percent(share));
            }
            painter.setPen(palette().color(QPalette::Mid));
            painter.drawRect(cell);
        }
    painter.setPen(palette().color(QPalette::Text));
    painter.drawRect(frame);
}

AfView::AfView(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    warning_ = new QLabel;
    warning_->setWordWrap(true);
    layout->addWidget(warning_);
    summary_ = new QLabel;
    summary_->setWordWrap(true);
    QFont strong = summary_->font();
    strong.setBold(true);
    summary_->setFont(strong);
    layout->addWidget(summary_);
    // Its own choice, apart from the filters panel: it only changes the two tables of this tab (the map has nothing else to show).
    locatedOnly_ = new QCheckBox;
    locatedOnly_->setChecked(QSettings().value(QStringLiteral("view/afLocatedOnly"), false).toBool());
    connect(locatedOnly_, &QCheckBox::toggled, this, [this](bool on) {
        QSettings().setValue(QStringLiteral("view/afLocatedOnly"), on);
        refresh();
    });
    layout->addWidget(locatedOnly_);
    auto* frames = new QHBoxLayout;
    landscapeTitle_ = new QLabel;
    portraitTitle_ = new QLabel;
    landscape_ = new AfFrame(false);
    portrait_ = new AfFrame(true);
    for (const auto& [title, frame, stretch] : {std::tuple<QLabel*, AfFrame*, int>{landscapeTitle_, landscape_, 9}, {portraitTitle_, portrait_, 4}}) {
        auto* column = new QVBoxLayout;
        title->setAlignment(Qt::AlignHCenter);
        column->addWidget(title);
        column->addWidget(frame, 1);
        frames->addLayout(column, stretch);
    }
    layout->addLayout(frames, 3);
    auto* tables = new QHBoxLayout;
    cameras_ = table(3);
    modes_ = table(2);
    tables->addWidget(cameras_, 3);
    tables->addWidget(modes_, 2);
    layout->addLayout(tables, 1);
    retranslate();
}

void AfView::show(const Engine* engine, const Filter& filter) {
    engine_ = engine;
    filter_ = filter;
    refresh();
}

void AfView::retranslate() {
    warning_->setText(tr("Where the camera placed its autofocus area, not where the picture is sharp: if you focus and then recompose, "
                         "the map shows where you focused, not where the subject ended up. Use the filters panel to look at one camera, "
                         "lens or context."));
    locatedOnly_->setText(tr("Only count the photos with an AF position"));
    cameras_->setHorizontalHeaderLabels({tr("Camera"), tr("Shots"), tr("With a position")});
    modes_->setHorizontalHeaderLabels({tr("AF area mode"), tr("Shots")});
    landscape_->setAccessibleName(tr("Horizontal photos"));
    portrait_->setAccessibleName(tr("Vertical photos"));
    refresh();
}

void AfView::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && modes_) retranslate();
    QWidget::changeEvent(event);
}

void AfView::refresh() {
    exported_.clear();
    cameras_->setRowCount(0);
    modes_->setRowCount(0);
    const bool open = engine_ && engine_->dataset();
    const AfMap m = open ? engine_->afMap(filter_) : AfMap{};
    landscape_->set(m.landscape);
    portrait_->set(m.portrait);
    landscapeTitle_->setText(tr("Horizontal photos: %1").arg(whole(m.landscape.shots)));
    portraitTitle_->setText(tr("Vertical photos: %1").arg(whole(m.portrait.shots)));
    if (!open) {
        summary_->setText(tr("Open a catalog (File, Open catalog) to start."));
        return;
    }
    if (m.located == 0) {
        summary_->setText(tr("No shot of the selection says where the AF area was. Some cameras do not record it, or Sillage does not "
                             "read it yet; photos indexed by an earlier version must be read again (Index, Reindex everything)."));
    } else {
        QString text = tr("Position known for %1 of %2 shots (%3).").arg(whole(m.located), whole(m.shots),
                                                                        percent(static_cast<double>(m.located) / static_cast<double>(m.shots)));
        if (m.medianSize) text += QLatin1Char(' ') + tr("Typical AF area: %1 of the frame.").arg(percent(*m.medianSize, 1));
        summary_->setText(text);
    }
    // With the box ticked, the photos without a position leave both tables, and the column that repeated the count goes.
    const bool only = locatedOnly_->isChecked();
    cameras_->setColumnHidden(2, only);
    for (const AfCamera& c : m.cameras) {
        if (only && c.located == 0) continue;
        const int row = cameras_->rowCount();
        cameras_->insertRow(row);
        fill(cameras_, row, {QString::fromStdString(c.camera), whole(only ? c.located : c.shots), whole(c.located)});
    }
    for (const AfMode& x : m.modes) {
        if (only && x.located == 0) continue;
        const int row = modes_->rowCount();
        modes_->insertRow(row);
        fill(modes_, row, {QString::fromStdString(x.mode), whole(only ? x.located : x.shots)});
    }
    if (m.located == 0) return;
    exported_.append(QVariantList{tr("Photos"), tr("Column"), tr("Row"), tr("Shots")});
    for (const auto& [name, grid] : {std::pair<QString, const AfGrid*>{tr("Horizontal"), &m.landscape}, {tr("Vertical"), &m.portrait}})
        for (std::size_t c = 0; c < grid->cells.size(); ++c)
            if (grid->cells[c] > 0)
                exported_.append(QVariantList{name, static_cast<int>(c % kAfColumns + 1), static_cast<int>(c / kAfColumns + 1),
                                              static_cast<qlonglong>(grid->cells[c])});
}

}  // namespace sillage::app

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "MatrixView.h"

#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QScrollArea>
#include <QSettings>
#include <QSignalBlocker>
#include <QVBoxLayout>

#include "HeatMap.h"
#include "Labels.h"

namespace sillage::app {

namespace {

void select(QComboBox* box, Choice wanted) {
    const int i = box->findData(wanted);
    if (i >= 0) box->setCurrentIndex(i);
}

// A row or column heading: the words of a category, or the label the engine gave to a bucket.
QStringList headings(const Axis& axis, const std::vector<std::string>& keys) {
    QStringList out;
    for (const std::string& k : keys) out << (axis.numeric ? QString::fromStdString(k) : categoryLabel(axis.dim, k));
    return out;
}

}  // namespace

MatrixView::MatrixView(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    auto* top = new QHBoxLayout;
    rowsLabel_ = new QLabel;
    colsLabel_ = new QLabel;
    measureLabel_ = new QLabel;
    rows_ = new QComboBox;
    cols_ = new QComboBox;
    measure_ = new QComboBox;
    for (Choice c : axisChoices()) {
        rows_->addItem(QString(), c);
        cols_->addItem(QString(), c);
    }
    for (Measure m : measures()) measure_->addItem(QString(), static_cast<int>(m));
    select(rows_, choiceOf(Dim::Camera));
    select(cols_, choiceOf(Dim::Year));
    for (QWidget* w : {static_cast<QWidget*>(rowsLabel_), static_cast<QWidget*>(rows_), static_cast<QWidget*>(colsLabel_),
                       static_cast<QWidget*>(cols_), static_cast<QWidget*>(measureLabel_), static_cast<QWidget*>(measure_)})
        top->addWidget(w);
    detail_ = new QCheckBox;
    detail_->setChecked(QSettings().value(QStringLiteral("view/shortFocalsCross"), false).toBool());
    top->addWidget(detail_);
    top->addStretch();
    layout->addLayout(top);

    map_ = new HeatMap;
    auto* scroll = new QScrollArea;
    scroll->setWidget(map_);  // the map gives its own size: a big matrix scrolls
    layout->addWidget(scroll, 1);

    caption_ = new QLabel;
    caption_->setWordWrap(true);
    layout->addWidget(caption_);

    for (QComboBox* box : {rows_, cols_, measure_}) connect(box, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { refresh(); });
    connect(detail_, &QCheckBox::toggled, this, [this](bool on) {
        QSettings().setValue(QStringLiteral("view/shortFocalsCross"), on);
        refresh();
    });
    retranslate();
}

void MatrixView::show(const Engine* engine, const Filter& filter) {
    engine_ = engine;
    filter_ = filter;
    refresh();
}

void MatrixView::retranslate() {
    rowsLabel_->setText(tr("Rows:"));
    colsLabel_->setText(tr("Columns:"));
    measureLabel_->setText(tr("Cell value:"));
    detail_->setText(tr("Detailed short focal lengths"));
    const QSignalBlocker a(rows_), b(cols_), c(measure_);
    for (QComboBox* box : {rows_, cols_})
        for (int i = 0; i < box->count(); ++i) box->setItemText(i, choiceName(box->itemData(i).toInt()));
    for (int i = 0; i < measure_->count(); ++i) measure_->setItemText(i, measureName(static_cast<Measure>(measure_->itemData(i).toInt())));
    refresh();
}

void MatrixView::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && rows_) retranslate();
    QWidget::changeEvent(event);
}

void MatrixView::refresh() {
    exported_.clear();
    detail_->setVisible(isFocal(rows_->currentData().toInt()) || isFocal(cols_->currentData().toInt()));
    if (!engine_ || !engine_->dataset()) {
        map_->setData({});
        caption_->setText(tr("Open a catalog (File, Open catalog) to start."));
        return;
    }
    Axis rowAxis = axisOf(rows_->currentData().toInt()), colAxis = axisOf(cols_->currentData().toInt());
    if (detail_->isChecked())
        for (Axis* a : {&rowAxis, &colAxis})
            if (a->numeric) a->ranges = detailedRanges(a->num);
    const Measure what = static_cast<Measure>(measure_->currentData().toInt());
    const Matrix m = engine_->matrix(filter_, rowAxis, colAxis, what);
    if (!m.error.empty()) {
        map_->setData({});
        caption_->setText(QString::fromStdString(m.error));
        return;
    }

    HeatData heat;
    heat.rows = headings(rowAxis, m.rowLabels);
    heat.cols = headings(colAxis, m.colLabels);
    for (const Cell& cell : m.cells) {
        HeatCell h;
        h.photos = static_cast<qint64>(cell.photos);
        // Nothing to show where no photo of the cell has the information: blank, never a zero.
        const bool shown = what == Measure::Count ? true : cell.stat.value.has_value();
        if (shown) {
            h.value = what == Measure::Count ? static_cast<double>(cell.photos) : *cell.stat.value;
            h.text = formatMeasure(what, *h.value);
        }
        heat.cells.append(h);
    }
    // The file: the columns across, the rows down, the numbers as they are (blank where no photo has the information).
    {
        QVariantList header{choiceName(rows_->currentData().toInt()) + QStringLiteral(" / ") + choiceName(cols_->currentData().toInt())};
        for (const QString& c : heat.cols) header << c;
        exported_.append(header);
        for (int r = 0; r < heat.rows.size(); ++r) {
            QVariantList line{heat.rows[r]};
            for (int c = 0; c < heat.cols.size(); ++c) {
                const HeatCell& h = heat.cells[r * heat.cols.size() + c];
                line << (h.value ? QVariant(what == Measure::Count ? QVariant(static_cast<qlonglong>(h.photos)) : QVariant(*h.value)) : QVariant());
            }
            exported_.append(line);
        }
    }
    map_->setData(std::move(heat));

    const QLocale locale;
    caption_->setText(tr("%1 photos placed in the table, %2 left out because a value is missing or unreadable.")
                          .arg(locale.toString(static_cast<qulonglong>(m.classified)), locale.toString(static_cast<qulonglong>(m.unclassified))));
}

}  // namespace sillage::app

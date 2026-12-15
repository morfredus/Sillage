// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "QualityView.h"

#include <cmath>

#include <QBrush>
#include <QEvent>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QTableWidget>
#include <QVBoxLayout>

#include "Labels.h"

namespace sillage::app {

namespace {

QTableWidgetItem* number(qulonglong value, bool warn = false) {
    auto* item = new QTableWidgetItem(QLocale().toString(value));
    item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    if (warn) item->setForeground(QBrush(Qt::red));  // an unreadable value is a defect to look at
    return item;
}

}  // namespace

QualityView::QualityView(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    table_ = new QTableWidget(0, 6);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionMode(QAbstractItemView::NoSelection);
    table_->verticalHeader()->setVisible(false);
    table_->horizontalHeader()->setStretchLastSection(true);
    layout->addWidget(table_, 1);

    groups_ = new QLabel;
    groups_->setWordWrap(true);
    layout->addWidget(groups_);
    caption_ = new QLabel;
    caption_->setWordWrap(true);
    layout->addWidget(caption_);
    retranslate();
}

void QualityView::show(const Engine* engine, const Filter& filter) {
    engine_ = engine;
    filter_ = filter;
    refresh();
}

void QualityView::retranslate() {
    table_->setHorizontalHeaderLabels({tr("Field"), tr("Group"), tr("Known"), tr("Missing"), tr("Unreadable"), tr("Known share")});
    refresh();
}

void QualityView::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && table_) retranslate();
    QWidget::changeEvent(event);
}

void QualityView::refresh() {
    exported_.clear();
    table_->setRowCount(0);
    groups_->clear();
    if (!engine_ || !engine_->dataset()) {
        caption_->setText(tr("Open a catalog (File, Open catalog) to start."));
        return;
    }
    const Quality q = engine_->quality(filter_);
    const QLocale locale;
    table_->setRowCount(static_cast<int>(q.fields.size()));
    exported_.append({tr("Field"), tr("Group"), tr("Known"), tr("Missing"), tr("Unreadable"), tr("Known share (%)")});
    for (const FieldQuality& f : q.fields)
        exported_.append({fieldName(f.field), groupName(f.group), static_cast<qlonglong>(f.known), static_cast<qlonglong>(f.absent),
                          static_cast<qlonglong>(f.unusable), q.photos > 0 ? QVariant(std::round(1000.0 * f.knownRate) / 10.0) : QVariant()});
    for (std::size_t i = 0; i < q.fields.size(); ++i) {
        const FieldQuality& f = q.fields[i];
        const int row = static_cast<int>(i);
        table_->setItem(row, 0, new QTableWidgetItem(fieldName(f.field)));
        table_->setItem(row, 1, new QTableWidgetItem(groupName(f.group)));
        table_->setItem(row, 2, number(f.known));
        table_->setItem(row, 3, number(f.absent));
        table_->setItem(row, 4, number(f.unusable, f.unusable > 0));
        const QString share = q.photos > 0 ? locale.toString(100.0 * f.knownRate, 'f', 1) + locale.percent() : QString();
        auto* shareItem = new QTableWidgetItem(share);
        shareItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        table_->setItem(row, 5, shareItem);
    }
    table_->resizeColumnsToContents();

    // A group is complete for a photo when every one of its fields is known: how many photos are, how many have none.
    QStringList lines;
    for (const GroupQuality& g : q.groups)
        lines << tr("%1: %2 photos with every field known, %3 with none known.")
                     .arg(groupName(g.group), locale.toString(static_cast<qulonglong>(g.complete)), locale.toString(static_cast<qulonglong>(g.empty)));
    groups_->setText(lines.join(QLatin1Char('\n')));
    caption_->setText(tr("%1 photos. Missing: no file (photo or sidecar) gives the information. Unreadable: a file has it, but it cannot be read or does not follow the format.").arg(locale.toString(static_cast<qulonglong>(q.photos))));
}

}  // namespace sillage::app

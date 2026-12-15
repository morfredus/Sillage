// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "ComparisonView.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QTableWidget>
#include <QVBoxLayout>

#include "FilterPanel.h"
#include "Labels.h"

namespace sillage::app {

ComparisonView::ComparisonView(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);

    auto* panels = new QHBoxLayout;
    panelA_ = new FilterPanel;
    panelB_ = new FilterPanel;
    titleA_ = new QLabel;
    titleB_ = new QLabel;
    for (auto [title, panel] : {std::pair<QLabel*, FilterPanel*>{titleA_, panelA_}, {titleB_, panelB_}}) {
        auto* column = new QVBoxLayout;
        column->addWidget(title);
        column->addWidget(panel, 1);
        panels->addLayout(column, 1);
    }
    layout->addLayout(panels, 1);

    table_ = new QTableWidget(0, 3);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionMode(QAbstractItemView::NoSelection);
    table_->verticalHeader()->setVisible(false);
    // The two groups get the same width, so a long list of lenses wraps instead of cutting off.
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    table_->setWordWrap(true);
    layout->addWidget(table_, 2);

    caption_ = new QLabel;
    caption_->setWordWrap(true);
    layout->addWidget(caption_);

    connect(panelA_, &FilterPanel::changed, this, &ComparisonView::refresh);
    connect(panelB_, &FilterPanel::changed, this, &ComparisonView::refresh);
    retranslate();
}

void ComparisonView::show(const Engine* engine) {
    engine_ = engine;
    panelA_->setEngine(engine);
    panelB_->setEngine(engine);
    refresh();
}

void ComparisonView::retranslate() {
    titleA_->setText(tr("Group A"));
    titleB_->setText(tr("Group B"));
    table_->setHorizontalHeaderLabels({tr("Measure"), tr("Group A"), tr("Group B")});
    refresh();
}

void ComparisonView::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && table_) retranslate();
    QWidget::changeEvent(event);
}

void ComparisonView::refresh() {
    exported_.clear();
    table_->setRowCount(0);
    if (!engine_ || !engine_->dataset()) {
        caption_->setText(tr("Open a catalog (File, Open catalog) to start."));
        return;
    }
    const Summary a = engine_->summary(panelA_->filter());
    const Summary b = engine_->summary(panelB_->filter());
    const QStringList labels = summaryLabels(), valuesA = summaryValues(a), valuesB = summaryValues(b);

    // The tooltip of a value says on how many photos of the group it stands.
    const Stat* statsA[] = {nullptr, &a.focalLength, &a.aperture, &a.iso, &a.shutterSpeed, &a.rating, &a.edited, &a.rejected, &a.picked, &a.keyword};
    const Stat* statsB[] = {nullptr, &b.focalLength, &b.aperture, &b.iso, &b.shutterSpeed, &b.rating, &b.edited, &b.rejected, &b.picked, &b.keyword};
    table_->setRowCount(static_cast<int>(labels.size()));
    exported_.append({tr("Measure"), tr("Group A"), tr("Group B")});
    for (int row = 0; row < labels.size(); ++row) exported_.append({labels[row], valuesA[row], valuesB[row]});
    for (int row = 0; row < labels.size(); ++row) {
        table_->setItem(row, 0, new QTableWidgetItem(labels[row]));
        auto* left = new QTableWidgetItem(valuesA[row]);
        auto* right = new QTableWidgetItem(valuesB[row]);
        if (row < 10 && statsA[row]) {
            left->setToolTip(knownText(*statsA[row]));
            right->setToolTip(knownText(*statsB[row]));
        }
        table_->setItem(row, 1, left);
        table_->setItem(row, 2, right);
    }
    table_->resizeRowsToContents();
    caption_->setText(tr("Each group has its own conditions; the filters of the other tabs are not applied here."));
}

}  // namespace sillage::app

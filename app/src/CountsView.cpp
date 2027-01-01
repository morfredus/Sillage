// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "CountsView.h"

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

#include "BarChart.h"
#include "Labels.h"

namespace sillage::app {

namespace {
constexpr int kMaxBars = 20;
}

CountsView::CountsView(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    auto* top = new QHBoxLayout;
    groupLabel_ = new QLabel;
    group_ = new QComboBox;
    for (Choice c : countChoices()) group_->addItem(QString(), c);
    top->addWidget(groupLabel_);
    top->addWidget(group_);
    detail_ = new QCheckBox;
    detail_->setChecked(QSettings().value(QStringLiteral("view/shortFocalsCounts"), false).toBool());
    top->addWidget(detail_);
    top->addStretch();
    layout->addLayout(top);

    chart_ = new BarChart;
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(chart_);
    layout->addWidget(scroll, 1);

    caption_ = new QLabel;
    caption_->setWordWrap(true);
    layout->addWidget(caption_);

    connect(group_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { refresh(); });
    connect(detail_, &QCheckBox::toggled, this, [this](bool on) {
        QSettings().setValue(QStringLiteral("view/shortFocalsCounts"), on);
        refresh();
    });
    retranslate();
}

void CountsView::show(const Engine* engine, const Filter& filter) {
    engine_ = engine;
    filter_ = filter;
    refresh();
}

void CountsView::retranslate() {
    groupLabel_->setText(tr("Group by:"));
    detail_->setText(tr("Detailed short focal lengths"));
    // Changing the texts of the list must not look like the person choosing another grouping.
    const QSignalBlocker blocker(group_);
    for (int i = 0; i < group_->count(); ++i) group_->setItemText(i, choiceName(group_->itemData(i).toInt()));
    refresh();
}

void CountsView::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && group_) retranslate();
    QWidget::changeEvent(event);
}

void CountsView::refresh() {
    exported_.clear();
    detail_->setVisible(isFocal(group_->currentData().toInt()));
    if (!engine_ || !engine_->dataset()) {
        chart_->setBars({});
        caption_->setText(tr("Open a catalog (File, Open catalog) to start."));
        return;
    }
    const Choice choice = group_->currentData().toInt();
    const Counts counts = isNumeric(choice) ? engine_->histogram(filter_, axisOf(choice).num,
                                                         detail_->isChecked() ? detailedRanges(axisOf(choice).num) : std::vector<Range>{}) : engine_->count(filter_, dimOf(choice));

    exported_.append({choiceName(choice), tr("Photos")});
    for (const CountRow& row : counts.rows)
        exported_.append({isNumeric(choice) ? QString::fromStdString(row.label) : categoryLabel(dimOf(choice), row.label), static_cast<qlonglong>(row.count)});
    if (counts.outside > 0) exported_.append({tr("Outside the ranges"), static_cast<qlonglong>(counts.outside)});
    if (counts.absent > 0) exported_.append({tr("Missing"), static_cast<qlonglong>(counts.absent)});
    if (counts.unusable > 0) exported_.append({tr("Unreadable"), static_cast<qlonglong>(counts.unusable)});

    // The most frequent values one by one, the rest together: a chart of hundreds of lenses would say nothing.
    // A histogram keeps all its buckets, in their natural order.
    QVector<Bar> bars;
    qint64 others = 0;
    int hidden = 0;
    for (std::size_t i = 0; i < counts.rows.size(); ++i) {
        const CountRow& row = counts.rows[i];
        if (isNumeric(choice) || static_cast<int>(i) < kMaxBars) {
            bars.append({isNumeric(choice) ? QString::fromStdString(row.label) : categoryLabel(dimOf(choice), row.label),
                         static_cast<qint64>(row.count)});
        } else {
            others += static_cast<qint64>(row.count);
            ++hidden;
        }
    }
    if (hidden > 0) bars.append({tr("Other values (%1)").arg(hidden), others});
    // Known values that fit no bucket: without this bar the buckets would add up to less than "known".
    if (counts.outside > 0) bars.append({tr("Outside the ranges"), static_cast<qint64>(counts.outside)});
    chart_->setBars(bars);

    const QLocale locale;
    caption_->setText(tr("%1 photos. Known: %2, missing: %3, unreadable: %4.")
                          .arg(locale.toString(static_cast<qulonglong>(counts.total)), locale.toString(static_cast<qulonglong>(counts.known)),
                               locale.toString(static_cast<qulonglong>(counts.absent)), locale.toString(static_cast<qulonglong>(counts.unusable))));
}

}  // namespace sillage::app

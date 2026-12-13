// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "FilterPanel.h"

#include <QEvent>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QSet>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "Labels.h"

namespace sillage::app {

namespace {

// A group (top level) holds a Dim, or kFlagGroup; a value (child) holds its own Dim, its key and the plain text the search
// looks into (the shown text also carries the count).
constexpr int kDimRole = Qt::UserRole;
constexpr int kKeyRole = Qt::UserRole + 1;
constexpr int kCountRole = Qt::UserRole + 2;
constexpr int kLabelRole = Qt::UserRole + 3;
constexpr int kFlagGroup = -1;  // Picked and Rejected under one title, as the cataloguers do

// Where a long list is worth a search box: a catalog holds dozens of cameras and lenses. The other groups have a few values.
bool searchable(int group) {
    return group == static_cast<int>(Dim::Camera) || group == static_cast<int>(Dim::Lens) || group == static_cast<int>(Dim::FileType);
}

bool isValue(const QTreeWidgetItem* child) { return child->data(0, kKeyRole).isValid(); }

QString groupName(int group) { return group == kFlagGroup ? FilterPanel::tr("Flag") : dimName(static_cast<Dim>(group)); }

}  // namespace

FilterPanel::FilterPanel(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    // A little room around the panel: the year boxes must not touch the edge of the window.
    layout->setContentsMargins(8, 6, 6, 6);

    auto* years = new QHBoxLayout;
    yearLabel_ = new QLabel;
    from_ = new QSpinBox;
    to_ = new QSpinBox;
    years->addWidget(yearLabel_);
    years->addWidget(from_, 1);
    years->addWidget(to_, 1);
    layout->addLayout(years);

    tree_ = new QTreeWidget;
    tree_->setHeaderHidden(true);
    layout->addWidget(tree_, 1);

    reset_ = new QPushButton;
    layout->addWidget(reset_);

    connect(tree_, &QTreeWidget::itemChanged, this, [this] {
        if (populating_) return;
        refreshTitles();
        emit changed();
    });
    connect(from_, qOverload<int>(&QSpinBox::valueChanged), this, [this] { if (!populating_) emit changed(); });
    connect(to_, qOverload<int>(&QSpinBox::valueChanged), this, [this] { if (!populating_) emit changed(); });
    connect(reset_, &QPushButton::clicked, this, &FilterPanel::reset);
    retranslate();
}

void FilterPanel::setEngine(const Engine* engine) {
    engine_ = engine;
    populate();
}

void FilterPanel::populate() {
    // What was checked, to check it again once the list is rebuilt (the words may have changed with the language).
    QSet<QPair<int, QString>> checked;
    for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
        const QTreeWidgetItem* top = tree_->topLevelItem(i);
        for (int j = 0; j < top->childCount(); ++j)
            if (isValue(top->child(j)) && top->child(j)->checkState(0) == Qt::Checked)
                checked.insert({top->child(j)->data(0, kDimRole).toInt(), top->child(j)->data(0, kKeyRole).toString()});
    }
    const int yearFrom = from_->value(), yearTo = to_->value();
    const bool hadYears = from_->isEnabled();

    populating_ = true;
    tree_->clear();
    const QLocale locale;
    if (engine_ && engine_->dataset()) {
        const auto addValue = [&](QTreeWidgetItem* top, Dim dim, const std::string& rowKey, const QString& label, std::size_t count) {
            auto* child = new QTreeWidgetItem(top);
            const QString key = QString::fromStdString(rowKey);
            child->setData(0, kDimRole, static_cast<int>(dim));
            child->setData(0, kKeyRole, key);
            child->setData(0, kCountRole, static_cast<qulonglong>(count));
            child->setData(0, kLabelRole, label);
            child->setText(0, QStringLiteral("%1  (%2)").arg(label, locale.toString(static_cast<qulonglong>(count))));
            child->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
            child->setCheckState(0, checked.contains({static_cast<int>(dim), key}) ? Qt::Checked : Qt::Unchecked);
        };
        for (Dim dim : filterDims()) {
            if (dim == Dim::Picked) continue;  // shown with Rejected, under "Flag"
            if (dim == Dim::Rejected) {
                // One title with two boxes, as the cataloguers show it: only the photos that carry the flag are of interest.
                auto* top = new QTreeWidgetItem(tree_);
                top->setData(0, kDimRole, kFlagGroup);
                for (Dim flag : {Dim::Picked, Dim::Rejected})
                    for (const CountRow& row : engine_->count(Filter{}, flag).rows)
                        if (row.label == "true") addValue(top, flag, row.label, dimName(flag), row.count);
                if (top->childCount() == 0) delete top;
                continue;
            }
            const Counts counts = engine_->count(Filter{}, dim);
            if (counts.rows.empty()) continue;
            auto* top = new QTreeWidgetItem(tree_);
            top->setData(0, kDimRole, static_cast<int>(dim));
            if (searchable(static_cast<int>(dim))) {
                // The first row is the search box: no value, no check; it narrows the list, it does not filter the photos.
                auto* row = new QTreeWidgetItem(top);
                row->setFlags(Qt::ItemIsEnabled);
                auto* box = new QLineEdit;
                box->setClearButtonEnabled(true);
                box->setPlaceholderText(tr("Search"));
                box->setText(searches_.value(static_cast<int>(dim)));
                tree_->setItemWidget(row, 0, box);
                connect(box, &QLineEdit::textChanged, this, [this, top, dim](const QString& text) {
                    searches_[static_cast<int>(dim)] = text;
                    applySearch(top);
                });
            }
            for (const CountRow& row : counts.rows) addValue(top, dim, row.label, categoryLabel(dim, row.label), row.count);
            applySearch(top);
        }
        // The years on offer are the ones the catalog holds; the lowest value of a box stands for "no limit".
        const Counts years = engine_->count(Filter{}, Dim::Year);
        int low = 0, high = 0;
        for (const CountRow& r : years.rows) {
            const int y = QString::fromStdString(r.label).toInt();
            if (low == 0 || y < low) low = y;
            high = std::max(high, y);
        }
        for (QSpinBox* box : {from_, to_}) {
            box->setEnabled(low > 0);
            box->setRange(low - 1, high);
            box->setSpecialValueText(tr("any"));
        }
        from_->setValue(hadYears && yearFrom >= low ? yearFrom : low - 1);
        to_->setValue(hadYears && yearTo >= low ? yearTo : low - 1);
    } else {
        for (QSpinBox* box : {from_, to_}) box->setEnabled(false);
    }
    populating_ = false;
    refreshTitles();
}

void FilterPanel::applySearch(QTreeWidgetItem* group) {
    const QString text = searches_.value(group->data(0, kDimRole).toInt()).trimmed();
    for (int j = 0; j < group->childCount(); ++j) {
        QTreeWidgetItem* child = group->child(j);
        if (isValue(child)) child->setHidden(!text.isEmpty() && !child->data(0, kLabelRole).toString().contains(text, Qt::CaseInsensitive));
    }
}

void FilterPanel::refreshTitles() {
    // Rewriting a title is not the person changing the filter.
    const QSignalBlocker blocker(tree_);
    for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
        QTreeWidgetItem* top = tree_->topLevelItem(i);
        int n = 0;
        // A value the search hides is still checked, and still counts: the title tells what the filter holds.
        for (int j = 0; j < top->childCount(); ++j) n += isValue(top->child(j)) && top->child(j)->checkState(0) == Qt::Checked;
        const QString name = groupName(top->data(0, kDimRole).toInt());
        top->setText(0, n > 0 ? QStringLiteral("%1 (%2)").arg(name).arg(n) : name);
        QFont font = tree_->font();
        font.setBold(n > 0);
        top->setFont(0, font);
    }
}

Filter FilterPanel::filter() const {
    Filter f;
    for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
        const QTreeWidgetItem* top = tree_->topLevelItem(i);
        for (int j = 0; j < top->childCount(); ++j) {
            const QTreeWidgetItem* child = top->child(j);
            if (isValue(child) && child->checkState(0) == Qt::Checked)
                f.categories[static_cast<Dim>(child->data(0, kDimRole).toInt())].push_back(child->data(0, kKeyRole).toString().toStdString());
        }
    }
    if (from_->isEnabled() && from_->value() > from_->minimum()) f.yearFrom = from_->value();
    if (to_->isEnabled() && to_->value() > to_->minimum()) f.yearTo = to_->value();
    return f;
}

void FilterPanel::reset() {
    populating_ = true;
    for (int i = 0; i < tree_->topLevelItemCount(); ++i) {
        QTreeWidgetItem* top = tree_->topLevelItem(i);
        for (int j = 0; j < top->childCount(); ++j)
            if (isValue(top->child(j))) top->child(j)->setCheckState(0, Qt::Unchecked);
        if (top->childCount() > 0 && !isValue(top->child(0)))
            if (auto* box = qobject_cast<QLineEdit*>(tree_->itemWidget(top->child(0), 0))) box->clear();  // also empties searches_
    }
    from_->setValue(from_->minimum());
    to_->setValue(to_->minimum());
    populating_ = false;
    refreshTitles();
    emit changed();
}

void FilterPanel::retranslate() {
    yearLabel_->setText(tr("Years:"));
    reset_->setText(tr("Clear filters"));
    for (QSpinBox* box : {from_, to_}) box->setSpecialValueText(tr("any"));
    populate();
}

void FilterPanel::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && tree_) retranslate();
    if (event->type() == QEvent::FontChange && tree_) refreshTitles();  // the bold titles are fonts of their own
    QWidget::changeEvent(event);
}

}  // namespace sillage::app

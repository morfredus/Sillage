// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <QWidget>

#include "CsvTable.h"
#include "sillage/engine.h"

class QCheckBox;
class QComboBox;
class QLabel;

namespace sillage::app {

class BarChart;

// Counts of the selected photos, grouped by one dimension or by the buckets of a number.
class CountsView : public QWidget {
    Q_OBJECT
public:
    explicit CountsView(QWidget* parent = nullptr);
    void show(const Engine* engine, const Filter& filter);
    CsvTable exportTable() const { return exported_; }  // every value, not the twenty of the chart

protected:
    void changeEvent(QEvent* event) override;

private:
    void refresh();
    void retranslate();

    const Engine* engine_ = nullptr;
    Filter filter_;
    CsvTable exported_;
    QLabel* groupLabel_ = nullptr;
    QComboBox* group_ = nullptr;
    QCheckBox* detail_ = nullptr;  // detailed short focal lengths, shown for a focal grouping
    BarChart* chart_ = nullptr;
    QLabel* caption_ = nullptr;
};

}  // namespace sillage::app

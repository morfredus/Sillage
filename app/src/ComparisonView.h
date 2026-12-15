// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <QWidget>

#include "CsvTable.h"
#include "sillage/engine.h"

class QLabel;
class QTableWidget;

namespace sillage::app {

class FilterPanel;

// Two groups of photos, each with its own conditions, summarised side by side. Both are calculated by the engine in
// the same way, so a difference between them is a difference between the photos, not between two methods.
class ComparisonView : public QWidget {
    Q_OBJECT
public:
    explicit ComparisonView(QWidget* parent = nullptr);
    void show(const Engine* engine);
    CsvTable exportTable() const { return exported_; }

protected:
    void changeEvent(QEvent* event) override;

private:
    void refresh();
    void retranslate();

    const Engine* engine_ = nullptr;
    CsvTable exported_;
    FilterPanel* panelA_ = nullptr;
    FilterPanel* panelB_ = nullptr;
    QLabel* titleA_ = nullptr;
    QLabel* titleB_ = nullptr;
    QTableWidget* table_ = nullptr;
    QLabel* caption_ = nullptr;
};

}  // namespace sillage::app

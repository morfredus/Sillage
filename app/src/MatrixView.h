// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <QWidget>

#include "CsvTable.h"
#include "sillage/engine.h"

class QCheckBox;
class QComboBox;
class QLabel;

namespace sillage::app {

class HeatMap;

// Two groupings crossed, with one measure in each cell: the camera used year after year, the median focal length of
// each lens, and so on. The numbers are the engine's, the window only colours them.
class MatrixView : public QWidget {
    Q_OBJECT
public:
    explicit MatrixView(QWidget* parent = nullptr);
    void show(const Engine* engine, const Filter& filter);
    CsvTable exportTable() const { return exported_; }

protected:
    void changeEvent(QEvent* event) override;

private:
    void refresh();
    void retranslate();

    const Engine* engine_ = nullptr;
    Filter filter_;
    CsvTable exported_;
    QLabel* rowsLabel_ = nullptr;
    QLabel* colsLabel_ = nullptr;
    QLabel* measureLabel_ = nullptr;
    QComboBox* rows_ = nullptr;
    QComboBox* cols_ = nullptr;
    QComboBox* measure_ = nullptr;
    QCheckBox* detail_ = nullptr;  // detailed short focal lengths, shown when an axis is a focal length
    HeatMap* map_ = nullptr;
    QLabel* caption_ = nullptr;
};

}  // namespace sillage::app

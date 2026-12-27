// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <QWidget>

#include "CsvTable.h"
#include "sillage/engine.h"

class QLabel;
class QTableWidget;

namespace sillage::app {

// What each lens was used for, with what these figures cannot say written above them. The numbers are the engine's
// (`Gear`); the window lays them out and never advises.
class GearView : public QWidget {
    Q_OBJECT
public:
    explicit GearView(QWidget* parent = nullptr);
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
    QLabel* warning_ = nullptr;
    QLabel* coverage_ = nullptr;
    QTableWidget* table_ = nullptr;
    QLabel* caption_ = nullptr;
};

}  // namespace sillage::app

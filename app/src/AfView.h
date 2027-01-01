// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <QWidget>

#include "CsvTable.h"
#include "sillage/engine.h"

class QCheckBox;
class QLabel;
class QTableWidget;

namespace sillage::app {

// One frame, cut in the cells of an `AfGrid`: the darker a cell, the more often the camera aimed there; the share is written in it.
class AfFrame : public QWidget {
public:
    explicit AfFrame(bool portrait, QWidget* parent = nullptr);
    void set(const AfGrid& grid);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    AfGrid grid_;
    bool portrait_;
};

// Where the camera placed its autofocus area: two frames (horizontal and vertical photos), then what each camera tells and the
// area modes used. The numbers are the engine's (`AfMap`).
class AfView : public QWidget {
    Q_OBJECT
public:
    explicit AfView(QWidget* parent = nullptr);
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
    QLabel* summary_ = nullptr;
    QCheckBox* locatedOnly_ = nullptr;
    QLabel* landscapeTitle_ = nullptr;
    QLabel* portraitTitle_ = nullptr;
    AfFrame* landscape_ = nullptr;
    AfFrame* portrait_ = nullptr;
    QTableWidget* cameras_ = nullptr;
    QTableWidget* modes_ = nullptr;
};

}  // namespace sillage::app

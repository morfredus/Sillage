// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <QWidget>

#include "CsvTable.h"
#include "sillage/engine.h"

class QLabel;
class QTableWidget;

namespace sillage::app {

// How complete the metadata of the selected photos is, field by field. A value that is absent (nobody says it) is
// told apart from one that is unusable (it is there but cannot be read).
class QualityView : public QWidget {
    Q_OBJECT
public:
    explicit QualityView(QWidget* parent = nullptr);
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
    QTableWidget* table_ = nullptr;
    QLabel* groups_ = nullptr;
    QLabel* caption_ = nullptr;
};

}  // namespace sillage::app

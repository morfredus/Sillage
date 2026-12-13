// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <QHash>
#include <QString>
#include <QWidget>

#include "sillage/engine.h"

class QPushButton;
class QSpinBox;
class QTreeWidget;
class QLabel;
class QTreeWidgetItem;

namespace sillage::app {

// The conditions a person puts on the photos. The values on offer come from the engine (what the catalog really
// holds, with its counts); what the panel gives back is an engine Filter, nothing else.
class FilterPanel : public QWidget {
    Q_OBJECT
public:
    explicit FilterPanel(QWidget* parent = nullptr);
    // Lists the values of `engine`'s dataset. The checks the person made are kept where the value still exists.
    void setEngine(const Engine* engine);
    Filter filter() const;
    // Clears every condition (the menu View, Reset the filters).
    void reset();

signals:
    void changed();

protected:
    void changeEvent(QEvent* event) override;

private:
    void populate();
    void retranslate();
    void refreshTitles();
    void applySearch(QTreeWidgetItem* group);

    const Engine* engine_ = nullptr;
    QTreeWidget* tree_ = nullptr;
    QLabel* yearLabel_ = nullptr;
    QSpinBox* from_ = nullptr;
    QSpinBox* to_ = nullptr;
    QPushButton* reset_ = nullptr;
    QHash<int, QString> searches_;  // what was typed in the search box of each group, by group
    bool populating_ = false;
};

}  // namespace sillage::app

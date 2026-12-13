// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <optional>

#include <QHash>
#include <QString>
#include <QWidget>

#include "sillage/engine.h"

class QComboBox;
class QPushButton;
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
    // Shows `filter` in the panel: the values it names are checked, the others are not. A value the catalog no longer
    // holds is ignored. Emits `changed` once.
    void setFilter(const Filter& filter);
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
    void refreshSaved();
    void saveCurrent();
    void renameSaved();
    void deleteSaved();
    void applySaved();

    const Engine* engine_ = nullptr;
    QTreeWidget* tree_ = nullptr;
    QLabel* yearLabel_ = nullptr;
    QComboBox* from_ = nullptr;
    QComboBox* to_ = nullptr;
    QComboBox* saved_ = nullptr;
    QPushButton* save_ = nullptr;
    QPushButton* rename_ = nullptr;
    QPushButton* delete_ = nullptr;
    QPushButton* reset_ = nullptr;
    QHash<int, QString> searches_;  // what was typed in the search box of each group, by group
    bool populating_ = false;
};

}  // namespace sillage::app

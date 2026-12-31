// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <optional>

#include <QHash>
#include <QString>
#include <QStringList>
#include <QWidget>

#include "sillage/engine.h"

class QCheckBox;
class QComboBox;
class QSpinBox;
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
    // holds is ignored and named in the answer (such as "Camera: Canon EOS 40D", "Year: 2009"), so that the person can be
    // told the filter is not whole. Emits `changed` once.
    QStringList setFilter(const Filter& filter);
    // The names of the filters kept by the person, in order. The window lists them in its menu.
    static QStringList savedNames();
    // Applies the saved filter of that name as a choice in the list does (and says what the catalog lacks of it).
    // False when there is no such filter, or when it cannot be read.
    bool applySavedByName(const QString& name);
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
    bool applyNamed(const QString& name);

    const Engine* engine_ = nullptr;
    QTreeWidget* tree_ = nullptr;
    QLabel* yearLabel_ = nullptr;
    QComboBox* from_ = nullptr;
    QComboBox* to_ = nullptr;
    QComboBox* saved_ = nullptr;
    QLabel* focalLabel_ = nullptr;
    QSpinBox* focalFrom_ = nullptr;  // 0 stands for "any", as in the year lists
    QSpinBox* focalTo_ = nullptr;
    QCheckBox* focal35_ = nullptr;   // the bounds are 35 mm equivalents
    QPushButton* save_ = nullptr;
    QPushButton* rename_ = nullptr;
    QPushButton* delete_ = nullptr;
    QPushButton* reset_ = nullptr;
    QHash<int, QString> searches_;  // what was typed in the search box of each group, by group
    bool populating_ = false;
};

}  // namespace sillage::app

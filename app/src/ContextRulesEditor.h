// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The keyword rules that give the context of a photo, edited here and kept in the settings. The widget only edits the
// rules and shows what the engine answers for them (the contexts it finds, the keywords no rule lists): it works nothing out.
// It is a page of the settings window, so it has no button of its own: the window that holds it decides when to keep.
#pragma once

#include <QWidget>
#include <QString>

#include "sillage/engine.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QPushButton;

namespace sillage::app {

// The rules kept in the settings (none at first), and the way to keep them.
ContextRules savedContextRules();
void saveContextRules(const ContextRules& rules);

class ContextRulesEditor : public QWidget {
    Q_OBJECT
public:
    // `engine`: the one that holds the catalog (none: no keyword to pick from), read for its keywords and never changed; the
    // editor tries the rules on a copy of its own.
    ContextRulesEditor(const Engine* engine, const ContextRules& start, QWidget* parent = nullptr);
    ContextRules rules() const { return rules_; }
    // Replaces the draft (the rules were changed elsewhere), or the photos it is tried on (another catalog was opened).
    void setRules(const ContextRules& rules);
    void setCatalog(const Engine& engine);
    // False, and the person told, when a context has no name: the window that keeps the rules asks before it does.
    bool validate();
    // The rules as a JSON file, to move them to another computer; importing replaces the draft (the settings window keeps it only on OK).
    bool exportFile(const QString& path) const;
    bool importFile(const QString& path, QString* error = nullptr);

protected:
    void changeEvent(QEvent* event) override;

private:
    void retranslate();
    void fillRules(int select);
    void selectRule(int row);
    void fillKeywords();
    void markKeywords();
    void applyKeywordFilter();
    void keywordToggled(QListWidgetItem* item);
    void ruleRenamed(QListWidgetItem* item);
    void addRule();
    void removeRule();
    void moveRule(int by);
    void refreshResult();
    void showKeywordList();
    void chooseExport();
    void chooseImport();

    Engine preview_;  // the catalog's photos with the draft rules: what the engine says about them is shown
    ContextRules rules_;
    bool filling_ = false;
    QLabel* note_ = nullptr;
    QLabel* priorityLabel_ = nullptr;
    QComboBox* priority_ = nullptr;
    QListWidget* list_ = nullptr;
    QPushButton* add_ = nullptr;
    QPushButton* remove_ = nullptr;
    QPushButton* up_ = nullptr;
    QPushButton* down_ = nullptr;
    QPushButton* import_ = nullptr;
    QPushButton* export_ = nullptr;
    QLabel* keywordsTitle_ = nullptr;
    QLabel* chosen_ = nullptr;
    QPushButton* pick_ = nullptr;
    QWidget* popup_ = nullptr;
    QLineEdit* search_ = nullptr;
    QCheckBox* onlyFree_ = nullptr;
    QListWidget* keywords_ = nullptr;
    QLabel* resultTitle_ = nullptr;
    QListWidget* result_ = nullptr;
    QLabel* resultNote_ = nullptr;
};

}  // namespace sillage::app

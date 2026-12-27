// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "ContextRulesEditor.h"

#include <algorithm>
#include <map>

#include <QCheckBox>
#include <QComboBox>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QSaveFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>

#include "Labels.h"
#include "sillage/text.h"

namespace sillage::app {

namespace {
constexpr int kKeywordRole = Qt::UserRole;
constexpr int kContextRole = Qt::UserRole + 1;
constexpr int kLabelRole = Qt::UserRole + 2;

QString fromStd(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

ContextRules savedContextRules() {
    ContextRules rules;
    contextRulesFromJson(QSettings().value(QStringLiteral("contexts/rules")).toString().toStdString(), rules);  // an unreadable text: no rule
    return rules;
}

void saveContextRules(const ContextRules& rules) {
    QSettings().setValue(QStringLiteral("contexts/rules"), QString::fromStdString(contextRulesToJson(rules)));
}

ContextRulesEditor::ContextRulesEditor(const Engine* engine, const ContextRules& start, QWidget* parent) : QWidget(parent), rules_(start) {
    if (engine) preview_.load(engine->dataset());
    preview_.setContextRules(rules_);

    note_ = new QLabel;
    note_->setWordWrap(true);
    priorityLabel_ = new QLabel;
    priorityLabel_->setWordWrap(true);
    priority_ = new QComboBox;
    priority_->addItem(QString(), true);
    priority_->addItem(QString(), false);
    priority_->setCurrentIndex(rules_.keywordsFirst ? 0 : 1);

    list_ = new QListWidget;
    list_->setObjectName(QStringLiteral("rules"));
    add_ = new QPushButton;
    remove_ = new QPushButton;
    up_ = new QPushButton;
    down_ = new QPushButton;
    auto* ruleButtons = new QHBoxLayout;
    for (QPushButton* b : {add_, remove_, up_, down_}) ruleButtons->addWidget(b);
    import_ = new QPushButton;
    export_ = new QPushButton;
    auto* fileButtons = new QHBoxLayout;
    fileButtons->addWidget(import_);
    fileButtons->addWidget(export_);
    auto* left = new QVBoxLayout;
    left->addWidget(list_, 1);
    left->addLayout(ruleButtons);
    left->addLayout(fileButtons);

    keywordsTitle_ = new QLabel;
    chosen_ = new QLabel;
    chosen_->setWordWrap(true);
    chosen_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    pick_ = new QPushButton;
    pick_->setObjectName(QStringLiteral("pickKeywords"));
    resultTitle_ = new QLabel;
    result_ = new QListWidget;
    result_->setObjectName(QStringLiteral("result"));
    result_->setSelectionMode(QAbstractItemView::NoSelection);
    resultNote_ = new QLabel;
    resultNote_->setWordWrap(true);
    auto* right = new QVBoxLayout;
    right->addWidget(keywordsTitle_);
    right->addWidget(chosen_);
    right->addWidget(pick_, 0, Qt::AlignLeft);
    right->addSpacing(8);
    right->addWidget(resultTitle_);
    right->addWidget(result_, 1);
    right->addWidget(resultNote_);

    // The drop-down of the keywords: a search box, a list with a box on each keyword, most used first (the order of the
    // engine). It stays open while boxes are ticked and closes when the pointer goes elsewhere.
    popup_ = new QWidget(this, Qt::Popup);
    search_ = new QLineEdit;
    search_->setClearButtonEnabled(true);
    onlyFree_ = new QCheckBox;
    keywords_ = new QListWidget;
    keywords_->setObjectName(QStringLiteral("keywords"));
    auto* popupLayout = new QVBoxLayout(popup_);
    popupLayout->addWidget(search_);
    popupLayout->addWidget(onlyFree_);
    popupLayout->addWidget(keywords_, 1);
    popup_->resize(360, 380);

    auto* columns = new QHBoxLayout;
    columns->addLayout(left, 1);
    columns->addLayout(right, 2);
    auto* priorityRow = new QHBoxLayout;
    priorityRow->addWidget(priorityLabel_, 1);
    priorityRow->addWidget(priority_);
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(note_);
    layout->addLayout(priorityRow);
    layout->addLayout(columns, 1);

    connect(list_, &QListWidget::currentRowChanged, this, &ContextRulesEditor::selectRule);
    connect(list_, &QListWidget::itemChanged, this, &ContextRulesEditor::ruleRenamed);
    connect(add_, &QPushButton::clicked, this, &ContextRulesEditor::addRule);
    connect(remove_, &QPushButton::clicked, this, &ContextRulesEditor::removeRule);
    connect(up_, &QPushButton::clicked, this, [this] { moveRule(-1); });
    connect(down_, &QPushButton::clicked, this, [this] { moveRule(1); });
    connect(pick_, &QPushButton::clicked, this, &ContextRulesEditor::showKeywordList);
    connect(import_, &QPushButton::clicked, this, &ContextRulesEditor::chooseImport);
    connect(export_, &QPushButton::clicked, this, &ContextRulesEditor::chooseExport);
    connect(search_, &QLineEdit::textChanged, this, &ContextRulesEditor::applyKeywordFilter);
    connect(onlyFree_, &QCheckBox::toggled, this, &ContextRulesEditor::applyKeywordFilter);
    connect(keywords_, &QListWidget::itemChanged, this, &ContextRulesEditor::keywordToggled);
    connect(priority_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] {
        rules_.keywordsFirst = priority_->currentData().toBool();
        refreshResult();
    });
    retranslate();
    fillRules(rules_.rules.empty() ? -1 : 0);
}

void ContextRulesEditor::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && note_) retranslate();
    QWidget::changeEvent(event);
}

void ContextRulesEditor::retranslate() {
    note_->setText(tr("A context is a reading of the keywords the photos already carry. Each rule below says \"these keywords give this "
                      "context\"; a photo gets the context of the first rule, from top to bottom, that one of its keywords matches. Case and "
                      "accents do not matter, and the keywords of the photos are never changed."));
    priorityLabel_->setText(tr("When a photo has a context in its folder (.morfphoto.json file) and the rules give another:"));
    priority_->setItemText(0, tr("The rules come first"));
    priority_->setItemText(1, tr("The folder file comes first"));
    add_->setText(tr("Add"));
    remove_->setText(tr("Remove"));
    up_->setText(tr("Up"));
    down_->setText(tr("Down"));
    import_->setText(tr("Import..."));
    export_->setText(tr("Export..."));
    keywordsTitle_->setText(tr("Keywords of the selected context:"));
    pick_->setText(tr("Choose keywords..."));
    search_->setPlaceholderText(tr("Search a keyword"));
    onlyFree_->setText(tr("Only the keywords no rule lists yet"));
    resultTitle_->setText(tr("What these rules give (photos of the catalog):"));
    fillRules(list_->currentRow());
}

void ContextRulesEditor::fillRules(int select) {
    filling_ = true;
    list_->clear();
    for (const ContextRule& r : rules_.rules) {
        auto* item = new QListWidgetItem(fromStd(r.context), list_);
        item->setFlags(item->flags() | Qt::ItemIsEditable);
    }
    filling_ = false;
    list_->setCurrentRow(select >= 0 && select < list_->count() ? select : -1);
    selectRule(list_->currentRow());
}

void ContextRulesEditor::selectRule(int row) {
    const bool has = row >= 0 && row < static_cast<int>(rules_.rules.size());
    remove_->setEnabled(has);
    up_->setEnabled(has && row > 0);
    down_->setEnabled(has && row + 1 < list_->count());
    pick_->setEnabled(has && preview_.dataset());
    if (!has) {
        chosen_->setText(tr("Add a context, then choose its keywords."));
    } else {
        QStringList names;
        for (const std::string& k : rules_.rules[static_cast<std::size_t>(row)].keywords) names << fromStd(k);
        chosen_->setText(names.isEmpty() ? tr("No keyword yet.") : names.join(QStringLiteral(", ")));
    }
    refreshResult();
}

void ContextRulesEditor::ruleRenamed(QListWidgetItem* item) {
    if (filling_) return;
    const int row = list_->row(item);
    if (row < 0 || row >= static_cast<int>(rules_.rules.size())) return;
    rules_.rules[static_cast<std::size_t>(row)].context = item->text().trimmed().toStdString();
    refreshResult();
}

void ContextRulesEditor::setRules(const ContextRules& rules) {
    rules_ = rules;
    priority_->setCurrentIndex(rules_.keywordsFirst ? 0 : 1);
    preview_.setContextRules(rules_);
    fillRules(rules_.rules.empty() ? -1 : 0);
}

void ContextRulesEditor::setCatalog(const Engine& engine) {
    preview_.load(engine.dataset());
    preview_.setContextRules(rules_);
    selectRule(list_->currentRow());
}

bool ContextRulesEditor::exportFile(const QString& path) const {
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return false;
    file.write(QByteArray::fromStdString(contextRulesToJson(rules_)));
    return file.commit();
}

bool ContextRulesEditor::importFile(const QString& path, QString* error) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        if (error) *error = file.errorString();
        return false;
    }
    ContextRules read;
    std::string why;
    if (!contextRulesFromJson(file.readAll().toStdString(), read, &why)) {
        if (error) *error = fromStd(why);
        return false;
    }
    setRules(read);
    return true;
}

void ContextRulesEditor::chooseExport() {
    const QString path = QFileDialog::getSaveFileName(this, tr("Export the rules"), QStringLiteral("context-rules.json"), tr("Rules (*.json)"));
    if (!path.isEmpty() && !exportFile(path)) QMessageBox::warning(this, tr("Export the rules"), tr("The file could not be written."));
}

void ContextRulesEditor::chooseImport() {
    const QString path = QFileDialog::getOpenFileName(this, tr("Import rules"), QString(), tr("Rules (*.json)"));
    if (path.isEmpty()) return;
    if (!rules_.rules.empty() && QMessageBox::question(this, tr("Import rules"), tr("The rules of this list will be replaced by those of the file. Go on?")) != QMessageBox::Yes) return;
    QString error;
    if (!importFile(path, &error)) QMessageBox::warning(this, tr("Import rules"), tr("This file holds no usable rules: %1").arg(error));
}

void ContextRulesEditor::addRule() {
    rules_.rules.push_back({tr("New context").toStdString(), {}});
    fillRules(static_cast<int>(rules_.rules.size()) - 1);
    list_->editItem(list_->currentItem());  // the name is typed at once
}

void ContextRulesEditor::removeRule() {
    const int row = list_->currentRow();
    if (row < 0) return;
    rules_.rules.erase(rules_.rules.begin() + row);
    fillRules(std::min(row, static_cast<int>(rules_.rules.size()) - 1));
}

void ContextRulesEditor::moveRule(int by) {
    const int row = list_->currentRow(), to = row + by;
    if (row < 0 || to < 0 || to >= static_cast<int>(rules_.rules.size())) return;
    std::swap(rules_.rules[static_cast<std::size_t>(row)], rules_.rules[static_cast<std::size_t>(to)]);
    fillRules(to);
}

// The keywords of the catalog, most used first as the engine gives them: built once when the list opens, then marked again
// (box, and the context the rules give each) after every change, without rebuilding the rows.
void ContextRulesEditor::fillKeywords() {
    filling_ = true;
    keywords_->clear();
    const QLocale locale;
    for (const KeywordUse& k : preview_.keywordUsage(Filter{})) {
        auto* item = new QListWidgetItem(keywords_);
        item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable);
        item->setData(kKeywordRole, fromStd(k.keyword));
        item->setData(kLabelRole, QStringLiteral("%1  (%2)").arg(fromStd(k.keyword), locale.toString(static_cast<qulonglong>(k.photos))));
    }
    filling_ = false;
    markKeywords();
}

void ContextRulesEditor::markKeywords() {
    const int row = list_->currentRow();
    const std::vector<std::string>* mine = row >= 0 ? &rules_.rules[static_cast<std::size_t>(row)].keywords : nullptr;
    std::map<std::string, std::string> contextOf;  // by keyword as written
    for (const KeywordUse& k : preview_.keywordUsage(Filter{})) contextOf[k.keyword] = k.context;
    filling_ = true;
    for (int i = 0; i < keywords_->count(); ++i) {
        QListWidgetItem* item = keywords_->item(i);
        const std::string word = item->data(kKeywordRole).toString().toStdString();
        const std::string& context = contextOf[word];
        bool inMine = false;
        if (mine)
            for (const std::string& m : *mine) inMine = inMine || text::fold(m) == text::fold(word);
        QString label = item->data(kLabelRole).toString();
        if (!context.empty() && !inMine) label += QStringLiteral("  - ") + categoryLabel(Dim::Context, context);
        item->setText(label);
        item->setCheckState(inMine ? Qt::Checked : Qt::Unchecked);
        item->setData(kContextRole, fromStd(context));
    }
    filling_ = false;
    applyKeywordFilter();
}

void ContextRulesEditor::applyKeywordFilter() {
    const std::string needle = text::fold(search_->text().toStdString());
    for (int i = 0; i < keywords_->count(); ++i) {
        QListWidgetItem* item = keywords_->item(i);
        const bool matches = needle.empty() || text::fold(item->data(kKeywordRole).toString().toStdString()).find(needle) != std::string::npos;
        const bool free = !onlyFree_->isChecked() || item->data(kContextRole).toString().isEmpty();
        item->setHidden(!(matches && free));
    }
}

// A box ticked or cleared: the keyword goes in or out of the rule, every spelling that reads the same together.
void ContextRulesEditor::keywordToggled(QListWidgetItem* item) {
    const int row = list_->currentRow();
    if (filling_ || row < 0) return;
    std::vector<std::string>& words = rules_.rules[static_cast<std::size_t>(row)].keywords;
    const std::string word = item->data(kKeywordRole).toString().toStdString();
    const std::string key = text::fold(word);
    words.erase(std::remove_if(words.begin(), words.end(), [&](const std::string& w) { return text::fold(w) == key; }), words.end());
    if (item->checkState() == Qt::Checked) words.push_back(word);
    selectRule(row);
    markKeywords();
}

void ContextRulesEditor::showKeywordList() {
    fillKeywords();
    popup_->move(pick_->mapToGlobal(QPoint(0, pick_->height())));
    popup_->show();
    search_->setFocus();
}

// What the engine finds with the draft: the contexts and how many photos each has, then what the rules leave out.
void ContextRulesEditor::refreshResult() {
    preview_.setContextRules(rules_);
    result_->clear();
    if (!preview_.dataset()) {
        resultNote_->setText(tr("Open a catalog to see what these rules give."));
        return;
    }
    const QLocale locale;
    const Counts counts = preview_.count(Filter{}, Dim::Context);
    for (const CountRow& r : counts.rows)
        result_->addItem(QStringLiteral("%1: %2").arg(categoryLabel(Dim::Context, r.label), locale.toString(static_cast<qulonglong>(r.count))));
    if (counts.rows.empty()) result_->addItem(tr("No photo has a context yet."));
    const Quality q = preview_.quality(Filter{});
    QString note = tr("%1 of %2 photos have no context.").arg(locale.toString(static_cast<qulonglong>(counts.total - counts.known)), locale.toString(static_cast<qulonglong>(counts.total)));
    if (q.keywordRules) {
        note += QStringLiteral(" ") + tr("%1 photos carry keywords that no rule lists (they keep their keywords).").arg(locale.toString(static_cast<qulonglong>(q.keywordsUnassociated)));
        if (q.keywordsAmbiguous > 0)
            note += QStringLiteral(" ") + tr("%1 photos match more than one rule: the first one decided.").arg(locale.toString(static_cast<qulonglong>(q.keywordsAmbiguous)));
    }
    resultNote_->setText(note);
}

bool ContextRulesEditor::validate() {
    for (const ContextRule& r : rules_.rules) {
        if (r.context.empty()) {
            QMessageBox::warning(this, tr("Contexts from keywords"), tr("Every context needs a name."));
            return false;
        }
    }
    rules_.version = 1;
    return true;
}

}  // namespace sillage::app

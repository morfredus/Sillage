// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The rules editor (a page of the settings): the widget edits the rules and shows what the engine says for them, it works nothing out. The keywords
// on offer come from the engine, a box ticked puts one in the selected rule, and the rules are kept in the settings.
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QTimer>

#include "ContextRulesEditor.h"

#include <QFile>
#include <QTemporaryDir>
#include "check.h"

using namespace sillage;
using namespace sillage::app;

namespace {

Photo shot(std::vector<std::string> keywords, const char* folderContext = nullptr) {
    Photo p;
    p.keywords = Value<std::vector<std::string>>::known(std::move(keywords));
    if (folderContext) p.context = Value<std::string>::known(folderContext);
    return p;
}

QPushButton* button(QWidget& w, const QString& text) {
    for (QPushButton* b : w.findChildren<QPushButton*>())
        if (b->text() == text) return b;
    return nullptr;
}

QListWidgetItem* keywordItem(QListWidget* list, const QString& keyword) {
    for (int i = 0; i < list->count(); ++i)
        if (list->item(i)->data(Qt::UserRole).toString() == keyword) return list->item(i);
    return nullptr;
}

QString allResult(const QWidget& d) {
    QString out;
    for (const QListWidgetItem* it : d.findChild<QListWidget*>(QStringLiteral("result"))->findItems(QString(), Qt::MatchContains)) out += it->text() + QLatin1Char('\n');
    for (const QLabel* l : d.findChildren<QLabel*>()) out += l->text() + QLatin1Char('\n');
    return out;
}

}  // namespace

int main(int argc, char** argv) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("sillage-test"));
    QCoreApplication::setApplicationName(QStringLiteral("test-contextrules"));
    QSettings().clear();

    DatasetBuilder b;
    for (int i = 0; i < 3; ++i) b.add(shot({"Voyage", "Bordeaux"}));
    b.add(shot({"vacances"}));
    b.add(shot({"Chat"}));
    b.add(shot({"Chat", "Jardin"}));
    b.add(shot({"Voyage", "Architecture"}));
    b.add(shot({}, "WORK"));
    Engine engine;
    engine.load(b.build());

    // Nothing is kept at first, and what is kept comes back as it was.
    CHECK(savedContextRules().rules.empty());
    ContextRules kept;
    kept.keywordsFirst = false;
    kept.rules = {{"Outings", {"Voyage"}}};
    saveContextRules(kept);
    const ContextRules back = savedContextRules();
    CHECK(!back.keywordsFirst && back.rules.size() == 1 && back.rules[0].context == "Outings" && back.rules[0].keywords.size() == 1);
    QSettings().setValue(QStringLiteral("contexts/rules"), QStringLiteral("not json"));
    CHECK(savedContextRules().rules.empty());   // an unreadable text means no rule, not a crash
    QSettings().clear();

    ContextRulesEditor dialog(&engine, ContextRules{});
    dialog.show();
    auto* rules = dialog.findChild<QListWidget*>(QStringLiteral("rules"));
    auto* keywords = dialog.findChild<QListWidget*>(QStringLiteral("keywords"));
    QPushButton* add = button(dialog, QStringLiteral("Add"));
    QPushButton* pick = button(dialog, QStringLiteral("Choose keywords..."));
    CHECK(rules && keywords && add && pick);
    CHECK(rules->count() == 0 && !pick->isEnabled());   // no rule selected: nothing to choose keywords for
    CHECK(allResult(dialog).contains(QStringLiteral("1 of 8 photos have no context.")) == false);   // the folder file gives one photo a context
    CHECK(allResult(dialog).contains(QStringLiteral("7 of 8 photos have no context.")));

    // Adding a context selects it and opens its name for typing.
    add->click();
    CHECK(rules->count() == 1 && rules->currentRow() == 0 && pick->isEnabled());
    rules->item(0)->setText(QStringLiteral("Trips"));
    {   // the rules go to a file and come back; a file that is not rules changes nothing
        QTemporaryDir dir;
        const QString file = dir.filePath(QStringLiteral("rules.json"));
        CHECK(dialog.exportFile(file));
        ContextRulesEditor other(&engine, ContextRules{});
        QString why;
        CHECK(other.importFile(file, &why) && other.rules().rules.size() == 1 && other.rules().rules[0].context == "Trips");
        QFile bad(dir.filePath(QStringLiteral("bad.json")));
        CHECK(bad.open(QIODevice::WriteOnly));
        bad.write("not rules");
        bad.close();
        CHECK(!other.importFile(bad.fileName(), &why) && !why.isEmpty() && other.rules().rules.size() == 1);
        CHECK(!other.importFile(dir.filePath(QStringLiteral("none.json")), &why));
    }
    pick->click();   // fills the list of keywords, most used first as the engine gives them
    CHECK(keywords->count() == 6);
    CHECK(keywords->item(0)->data(Qt::UserRole).toString() == QStringLiteral("Voyage"));
    CHECK(keywords->item(0)->text().startsWith(QStringLiteral("Voyage  (4)")));
    CHECK(keywords->item(0)->checkState() == Qt::Unchecked);

    // A box ticked puts the keyword in the rule, and the engine answers with the contexts it finds.
    keywordItem(keywords, QStringLiteral("Voyage"))->setCheckState(Qt::Checked);
    CHECK(dialog.rules().rules.size() == 1 && dialog.rules().rules[0].keywords.size() == 1);
    CHECK(allResult(dialog).contains(QStringLiteral("Trips: 4")));
    keywordItem(keywords, QStringLiteral("vacances"))->setCheckState(Qt::Checked);
    CHECK(allResult(dialog).contains(QStringLiteral("Trips: 5")));
    CHECK(allResult(dialog).contains(QStringLiteral("2 of 8 photos have no context.")));   // the two Chat photos; the folder file gives the eighth its context

    // The search box and the box "only the keywords no rule lists" only hide rows; the engine's list is untouched.
    auto* search = dialog.findChildren<QLineEdit*>().first();
    search->setText(QStringLiteral("JARDIN"));    // no case, no accent
    CHECK(!keywordItem(keywords, QStringLiteral("Jardin"))->isHidden() && keywordItem(keywords, QStringLiteral("Voyage"))->isHidden());
    search->clear();
    for (QCheckBox* box : dialog.findChildren<QCheckBox*>()) box->setChecked(true);
    CHECK(keywordItem(keywords, QStringLiteral("Voyage"))->isHidden() && !keywordItem(keywords, QStringLiteral("Chat"))->isHidden());
    for (QCheckBox* box : dialog.findChildren<QCheckBox*>()) box->setChecked(false);

    // A second context placed after the first: a photo with keywords of both takes the first one, and the answer says so.
    add->click();
    rules->item(1)->setText(QStringLiteral("Buildings"));
    pick->click();
    keywordItem(keywords, QStringLiteral("Architecture"))->setCheckState(Qt::Checked);
    keywordItem(keywords, QStringLiteral("Voyage"))->setCheckState(Qt::Checked);   // listed by the first rule as well
    CHECK(allResult(dialog).contains(QStringLiteral("1 photos match more than one rule: the first one decided.")));
    CHECK(allResult(dialog).contains(QStringLiteral("Trips: 5")));
    CHECK(keywordItem(keywords, QStringLiteral("vacances"))->data(Qt::UserRole + 1).toString() == QStringLiteral("Trips"));   // marked again after the change
    CHECK(!allResult(dialog).contains(QStringLiteral("Buildings:")));   // every Architecture photo is a Voyage photo
    button(dialog, QStringLiteral("Up"))->click();                      // now Buildings is first
    CHECK(rules->item(0)->text() == QStringLiteral("Buildings") && dialog.rules().rules[0].context == "Buildings");
    CHECK(allResult(dialog).contains(QStringLiteral("Buildings: 4")) && allResult(dialog).contains(QStringLiteral("Trips: 1")));   // Voyage now goes to Buildings
    button(dialog, QStringLiteral("Remove"))->click();
    CHECK(dialog.rules().rules.size() == 1 && dialog.rules().rules[0].context == "Trips");

    // Which source comes first is a choice of the same window.
    auto* priority = dialog.findChild<QComboBox*>();
    CHECK(priority && dialog.rules().keywordsFirst);
    priority->setCurrentIndex(1);
    CHECK(!dialog.rules().keywordsFirst);

    // A context without a name is refused by the window that keeps the rules; with a name, it passes.
    rules->item(0)->setText(QString());
    QTimer::singleShot(0, [] { if (QWidget* box = QApplication::activeModalWidget()) box->close(); });   // the warning, closed
    CHECK(!dialog.validate());
    rules->item(0)->setText(QStringLiteral("Trips"));
    CHECK(dialog.validate() && dialog.rules().rules[0].context == "Trips");

    // With no catalog the window opens and offers nothing to pick from.
    ContextRulesEditor empty(nullptr, kept);
    CHECK(button(empty, QStringLiteral("Choose keywords...")) && !button(empty, QStringLiteral("Choose keywords..."))->isEnabled());
    CHECK(allResult(empty).contains(QStringLiteral("Open a catalog to see what these rules give.")));
    return TEST_RESULT();
}

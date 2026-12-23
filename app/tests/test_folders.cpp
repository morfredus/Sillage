// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The watched-folders window on a small catalog: it lists the folders, stops watching one after the person confirms,
// and watches it again. The questions the window asks are answered by a timer (no one clicks here).
#include <QApplication>
#include <QDir>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>

#include "FoldersDialog.h"
#include "check.h"
#include "sillage/catalog.h"
#include "sillage/database.h"

using namespace sillage;
using namespace sillage::app;

namespace {

QPushButton* button(QWidget* parent, const QString& text) {
    for (QPushButton* b : parent->findChildren<QPushButton*>()) {
        if (b->text() == text) return b;
    }
    return nullptr;
}

// Presses a button that opens a message box, and answers the box with its first button of that kind.
void clickAndAnswer(QPushButton* b, QMessageBox::StandardButton answer) {
    QTimer::singleShot(100, [answer] {
        if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) box->button(answer)->click();
    });
    b->click();
}

// The same for a button that asks several questions, one after the other.
void clickAndAnswerAll(QPushButton* b, std::vector<QMessageBox::StandardButton> answers) {
    QTimer timer;
    std::size_t next = 0;
    QObject::connect(&timer, &QTimer::timeout, [&] {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (box && next < answers.size()) box->button(answers[next++])->click();
    });
    timer.start(50);
    b->click();
    CHECK_EQ(next, answers.size());
}

}  // namespace

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("sillage-test"));
    QCoreApplication::setApplicationName(QStringLiteral("test-folders"));

    QTemporaryDir dir;
    const std::string path = dir.filePath("c.db").toStdString();
    CHECK(QDir(dir.path()).mkdir("a") && QDir(dir.path()).mkdir("b"));
    const std::string a = dir.filePath("a").toStdString(), b = dir.filePath("b").toStdString();
    std::string error;
    {
        auto db = Database::open(path, Database::Mode::ReadWrite, &error);
        CHECK(db && db->migrate(&error));
        CHECK(db->exec("INSERT INTO folders (id, path, root_path, added_at, last_scan_at) VALUES (1,'" + a + "','/p','t','2026-12-01 10:00:00'), (2,'" + b + "','/p','t',NULL)", &error));
        CHECK(db->exec("INSERT INTO files (id, folder_id, path, directory, filename, size, mtime, state, first_seen_at, last_seen_at, last_indexed_at) VALUES "
                       "(1,1,'/p/a/1.jpg','/p/a','1.jpg',1,1,'present','t','t','t'), (2,1,'/p/a/2.jpg','/p/a','2.jpg',1,1,'present','t','t','t')", &error));
    }

    FoldersDialog dialog(QString::fromStdString(path));
    dialog.show();
    int changed = 0, addAsked = 0;
    QObject::connect(&dialog, &FoldersDialog::changed, [&] { ++changed; });
    QObject::connect(&dialog, &FoldersDialog::addRequested, [&] { ++addAsked; });
    CHECK_EQ(dialog.rowCount(), 2);

    QPushButton* stop = button(&dialog, QStringLiteral("Stop watching"));
    QPushButton* again = button(&dialog, QStringLiteral("Watch again"));
    QPushButton* add = button(&dialog, QStringLiteral("Add folders..."));
    CHECK(stop && again && add);
    CHECK(!stop->isEnabled() && !again->isEnabled());   // nothing selected

    auto* table = dialog.findChild<QTableWidget*>();
    table->selectRow(0);
    CHECK(stop->isEnabled() && !again->isEnabled());
    CHECK_EQ(table->item(0, 1)->text().toStdString(), std::string("2"));        // photos
    CHECK_EQ(table->item(0, 3)->text().toStdString(), std::string("Watched"));

    // Declining changes nothing.
    clickAndAnswer(stop, QMessageBox::No);
    CHECK_EQ(changed, 0);
    CHECK_EQ(table->item(0, 3)->text().toStdString(), std::string("Watched"));

    clickAndAnswer(stop, QMessageBox::Yes);
    CHECK_EQ(changed, 1);
    CHECK_EQ(table->item(0, 3)->text().toStdString(), std::string("Not watched"));
    CHECK_EQ(table->item(0, 1)->text().toStdString(), std::string("0"));         // its photos left the analyses
    CHECK_EQ(dialog.rowCount(), 2);                                               // and it stays listed, nothing erased
    table->selectRow(0);
    CHECK(!stop->isEnabled() && again->isEnabled());

    // Watching again says the photos return at the next pass.
    QTimer::singleShot(100, [] {
        if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) box->button(QMessageBox::Ok)->click();
    });
    again->click();
    CHECK_EQ(changed, 2);
    CHECK_EQ(table->item(0, 3)->text().toStdString(), std::string("Watched"));

    add->click();
    CHECK_EQ(addAsked, 1);

    // Purge is offered only with a folder set aside; declining erases nothing.
    QPushButton* erase = button(&dialog, QStringLiteral("Delete data..."));
    QPushButton* purge = button(&dialog, QStringLiteral("Purge..."));
    CHECK(erase && purge && !purge->isEnabled());
    table->selectRow(0);
    clickAndAnswer(stop, QMessageBox::Yes);
    CHECK(purge->isEnabled());
    clickAndAnswer(purge, QMessageBox::No);
    CHECK_EQ(dialog.rowCount(), 2);
    clickAndAnswer(purge, QMessageBox::Yes);
    CHECK_EQ(dialog.rowCount(), 1);
    table->selectRow(0);
    clickAndAnswer(erase, QMessageBox::Yes);
    CHECK_EQ(dialog.rowCount(), 0);

    // Watched folders gone from the disk are offered one by one: Cancel erases nothing, then only the "Yes" one goes.
    {
        auto db = Database::open(path, Database::Mode::ReadWrite, &error);
        CHECK(db->exec("INSERT INTO folders (id, path, root_path, added_at) VALUES (3,'" + dir.filePath("c").toStdString() + "','/p','t'), "
                       "(4,'" + dir.filePath("d").toStdString() + "','/p','t'), (5,'/unplugged/key/e','/unplugged','t')", &error));
    }
    FoldersDialog later(QString::fromStdString(path));
    later.show();
    QPushButton* sweep = button(&later, QStringLiteral("Purge..."));
    CHECK(sweep && sweep->isEnabled());
    clickAndAnswerAll(sweep, {QMessageBox::Yes, QMessageBox::Cancel});
    CHECK_EQ(later.rowCount(), 3);
    clickAndAnswerAll(sweep, {QMessageBox::No, QMessageBox::Yes});
    CHECK_EQ(later.rowCount(), 2);

    auto db = Database::open(path, Database::Mode::ReadOnly, &error);
    Catalog catalog(*db);
    CHECK_EQ(catalog.allFolders().size(), 2u);
    QSettings().clear();
    return TEST_RESULT();
}

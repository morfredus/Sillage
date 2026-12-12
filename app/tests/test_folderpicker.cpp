// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The folder picker takes several folders at once: two folders selected in its list come back together.
#include <QApplication>
#include <QDialogButtonBox>
#include <QDir>
#include <QPushButton>
#include <QFileDialog>
#include <QItemSelectionModel>
#include <QListView>
#include <QTemporaryDir>
#include <QThread>

#include "FolderPicker.h"
#include "check.h"

using namespace sillage::app;

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    QTemporaryDir root;
    CHECK(root.isValid());
    for (const char* name : {"one", "two", "three"}) CHECK(QDir(root.path()).mkpath(QLatin1String(name)));

    QFileDialog* dialog = makeFolderPicker(nullptr, QStringLiteral("Add folders"), root.path());
    dialog->show();
    QCoreApplication::processEvents();
    auto* list = dialog->findChild<QListView*>(QStringLiteral("listView"));
    CHECK(list != nullptr);
    if (list) {
        CHECK(list->selectionMode() == QAbstractItemView::ExtendedSelection);
        // Wait for the folder listing, which Qt fills in the background.
        // processEvents may return at once with nothing to do: sleep a little between two looks, for up to five seconds.
        for (int i = 0; i < 250 && list->model()->rowCount(list->rootIndex()) < 3; ++i) {
            QThread::msleep(20);
            QCoreApplication::processEvents();
        }
        CHECK_EQ(list->model()->rowCount(list->rootIndex()), 3);
        list->selectionModel()->select(list->model()->index(0, 0, list->rootIndex()), QItemSelectionModel::Select);
        list->selectionModel()->select(list->model()->index(1, 0, list->rootIndex()), QItemSelectionModel::Select);
        QCoreApplication::processEvents();
        // The real way out: the dialog's own button, which must close it with both folders still selected.
        auto* buttons = dialog->findChild<QDialogButtonBox*>();
        CHECK(buttons != nullptr);
        if (buttons) buttons->button(QDialogButtonBox::Open)->click();
        CHECK(dialog->result() == QDialog::Accepted);
        const QStringList picked = pickedFolders(dialog);
        CHECK_EQ(picked.size(), 2);
        for (const QString& path : picked) CHECK(QDir(path).exists());
        CHECK(picked.size() == 2 && picked[0] != picked[1]);
    }
    delete dialog;
    return TEST_RESULT();
}

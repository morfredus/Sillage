// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "FolderPicker.h"

#include <QAbstractItemView>
#include <QFileDialog>
#include <QFileSystemModel>
#include <QItemSelectionModel>

namespace sillage::app {

QFileDialog* makeFolderPicker(QWidget* parent, const QString& title, const QString& start) {
    auto* dialog = new QFileDialog(parent, title, start);
    dialog->setFileMode(QFileDialog::Directory);
    dialog->setOption(QFileDialog::ShowDirsOnly, true);
    // Without this Qt hands over to the system dialog, which cannot select more than one folder.
    dialog->setOption(QFileDialog::DontUseNativeDialog, true);
    // The folder list and the folder tree of the dialog: Qt keeps them single-selection in this mode.
    for (QAbstractItemView* view : dialog->findChildren<QAbstractItemView*>()) {
        if (view->objectName() == QLatin1String("listView") || view->objectName() == QLatin1String("treeView"))
            view->setSelectionMode(QAbstractItemView::ExtendedSelection);
    }
    return dialog;
}

QStringList pickedFolders(const QFileDialog* dialog) {
    // The list is shown in the list view mode and the tree in the detail mode; either way the selection holds one index
    // per column, so only the first column counts.
    const QString name = dialog->viewMode() == QFileDialog::List ? QStringLiteral("listView") : QStringLiteral("treeView");
    const auto* view = dialog->findChild<QAbstractItemView*>(name);
    QStringList folders;
    if (view && view->selectionModel()) {
        for (const QModelIndex& index : view->selectionModel()->selectedIndexes()) {
            if (index.column() != 0) continue;
            const QString path = index.data(QFileSystemModel::FilePathRole).toString();
            if (!path.isEmpty()) folders << path;
        }
    }
    return folders.isEmpty() ? dialog->selectedFiles() : folders;
}

QStringList chooseFolders(QWidget* parent, const QString& title, const QString& start) {
    QFileDialog* dialog = makeFolderPicker(parent, title, start);
    dialog->setAttribute(Qt::WA_DeleteOnClose, false);
    const QStringList chosen = dialog->exec() == QDialog::Accepted ? pickedFolders(dialog) : QStringList();
    delete dialog;
    return chosen;
}

}  // namespace sillage::app

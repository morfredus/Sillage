// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <string>
#include <vector>

#include <QWidget>

#include "CsvTable.h"
#include "sillage/engine.h"

class QLabel;
class QPushButton;
class QSortFilterProxyModel;
class QTableView;

namespace sillage::app {

class FilesModel;

// The files the filters keep: name, folder, date, camera, lens and position, and a way to each of them in the file manager.
// The engine knows no path: the window hands over the paths read from the catalog, one per row of the dataset.
class FilesView : public QWidget {
    Q_OBJECT
public:
    explicit FilesView(QWidget* parent = nullptr);
    void show(const Engine* engine, const Filter& filter, const std::vector<std::string>* paths);
    // Only `rows` (the files behind a bar of the profile), named by `what`, until the filters change or the person asks for all.
    void showOnly(const Engine* engine, const Selection& rows, const std::vector<std::string>* paths, const QString& what);
    CsvTable exportTable() const;  // the list as shown, in its order

protected:
    void changeEvent(QEvent* event) override;

private:
    void retranslate();
    QString pathAt(const QModelIndex& index) const;
    void openLocation(const QModelIndex& index);

    FilesModel* model_ = nullptr;
    QSortFilterProxyModel* sorted_ = nullptr;
    QTableView* table_ = nullptr;
    QLabel* caption_ = nullptr;
    QPushButton* all_ = nullptr;
    // What the filters keep, to come back to, and the name of what is shown instead (empty: the filtered list).
    const Engine* engine_ = nullptr;
    Filter filter_;
    const std::vector<std::string>* paths_ = nullptr;
    QString what_;
};

// Opens the file manager on the folder of `path` with the file selected (the folder alone where the system cannot).
void revealInFileManager(const QString& path);

}  // namespace sillage::app

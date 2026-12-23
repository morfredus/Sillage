// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The folders a catalog watches: see them, stop watching one, watch it again, erase its data. The rules (a soft removal that keeps
// every row and only leaves the analyses) are the catalog's; this window shows the folders and asks.
#pragma once

#include <QDialog>
#include <vector>

class QLabel;
class QPushButton;
class QTableWidget;

namespace sillage::app {

class FoldersDialog : public QDialog {
    Q_OBJECT
public:
    explicit FoldersDialog(const QString& catalog, QWidget* parent = nullptr);
    // Rows now listed (the test counts them).
    int rowCount() const;

signals:
    // A folder was removed, restored or erased: the analyses are no longer the same.
    void changed();
    // The person wants to add folders: the indexing window does it.
    void addRequested();

protected:
    void changeEvent(QEvent* event) override;

private:
    void retranslate();
    void reload();
    void removeSelected();
    void restoreSelected();
    void deleteSelected();
    void purge();
    void erase(const std::vector<int>& folderIds, bool removedToo);
    void updateButtons();

    QString catalog_;
    QLabel* note_ = nullptr;
    QTableWidget* table_ = nullptr;
    QPushButton* addButton_ = nullptr;
    QPushButton* removeButton_ = nullptr;
    QPushButton* restoreButton_ = nullptr;
    QPushButton* deleteButton_ = nullptr;
    QPushButton* purgeButton_ = nullptr;
    QPushButton* closeButton_ = nullptr;
};

}  // namespace sillage::app

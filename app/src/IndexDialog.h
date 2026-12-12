// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
//
// The window that indexes photo folders into a catalog. It collects the choices, runs an IndexJob in a worker thread
// and shows its progress; the reading itself belongs to the engine.
#pragma once

#include <QDialog>

#include "IndexJob.h"

class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QProgressBar;
class QPushButton;
class QThread;

namespace sillage::app {

class IndexDialog : public QDialog {
    Q_OBJECT
public:
    // `catalog` is proposed as the target (the one open in the main window, or the last one used).
    explicit IndexDialog(const QString& catalog, QWidget* parent = nullptr);
    ~IndexDialog() override;

signals:
    // The pass ended with something written: the catalog is worth loading again.
    void indexed(const QString& catalog);

protected:
    void changeEvent(QEvent* event) override;
    void reject() override;

public:
    // Puts folders in the list, to be read at the next Start (a folder already listed is left alone).
    void addFolders(const QStringList& folders);
    // Shows one progress report: the job's thread sends them here, and the help picture of a pass in progress uses it too.
    void onProgress(const IndexProgressInfo& info);

private:

private:
    void retranslate();
    void chooseCatalog();
    void addFolder();
    void removeFolder();
    void chooseExiftool();
    void refreshWatched();
    void refreshExiftool();
    void start();
    void onFinished(const IndexSummary& summary);
    void setRunning(bool running);
    QStringList providers() const;
    QStringList pendingFolders() const;

    QLineEdit* catalog_ = nullptr;
    QPushButton* catalogButton_ = nullptr;
    QListWidget* folders_ = nullptr;
    QPushButton* addButton_ = nullptr;
    QPushButton* removeButton_ = nullptr;
    QCheckBox* darktable_ = nullptr;
    QCheckBox* xmp_ = nullptr;
    QCheckBox* dxo_ = nullptr;
    QCheckBox* lightcraft_ = nullptr;
    QCheckBox* rawtherapee_ = nullptr;
    QCheckBox* full_ = nullptr;
    QLineEdit* exiftool_ = nullptr;
    QPushButton* exiftoolButton_ = nullptr;
    QLabel* exiftoolState_ = nullptr;
    QProgressBar* bar_ = nullptr;          // the whole pass
    QProgressBar* folderBar_ = nullptr;    // the folder in hand
    QLabel* counter_ = nullptr;
    QLabel* current_ = nullptr;
    QLabel* result_ = nullptr;
    QPushButton* startButton_ = nullptr;
    QPushButton* closeButton_ = nullptr;
    QLabel* catalogLabel_ = nullptr;
    QLabel* foldersLabel_ = nullptr;
    QLabel* providersLabel_ = nullptr;
    QLabel* exiftoolLabel_ = nullptr;

    QThread* thread_ = nullptr;
    IndexJob* job_ = nullptr;
    bool running_ = false;
    bool closeWhenDone_ = false;
};

}  // namespace sillage::app

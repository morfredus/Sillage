// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
//
// The window that chooses what to index: the catalog, the folders, the sidecar readers and ExifTool. It runs nothing
// itself: Start closes it and the request goes to the strip of the main window, which shows the pass whatever tab is open.
#pragma once

#include <QDialog>

#include "IndexJob.h"

class QCheckBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;

namespace sillage::app {

class LibraryBaseBox;

class IndexDialog : public QDialog {
    Q_OBJECT
public:
    // `catalog` is proposed as the target (the one open in the main window, or the last one used).
    explicit IndexDialog(const QString& catalog, QWidget* parent = nullptr);

    // What Start chose; meaningful once the window was accepted.
    IndexRequest request() const { return request_; }
    // Puts folders in the list, to be read at the next Start (a folder already listed is left alone).
    void addFolders(const QStringList& folders);

protected:
    void changeEvent(QEvent* event) override;

private:
    void retranslate();
    void chooseCatalog();
    void addFolder();
    void removeFolder();
    void chooseExiftool();
    void refreshWatched();
    void refreshExiftool();
    void start();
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
    QCheckBox* art_ = nullptr;
    QLineEdit* exiftool_ = nullptr;
    QPushButton* exiftoolButton_ = nullptr;
    QLabel* exiftoolState_ = nullptr;
    int exiftoolCheck_ = 0;  // the number of the last check: an older answer arriving late is ignored
    QList<LibraryBaseBox*> bases_;
    QLabel* basesLabel_ = nullptr;
    QLabel* result_ = nullptr;
    QPushButton* startButton_ = nullptr;
    QPushButton* closeButton_ = nullptr;
    QLabel* catalogLabel_ = nullptr;
    QLabel* foldersLabel_ = nullptr;
    QLabel* providersLabel_ = nullptr;
    QLabel* exiftoolLabel_ = nullptr;

    IndexRequest request_;
};

// The sidecar readers the person left ticked (all of them the first time).
QStringList savedProviders();

// Every sidecar reader the program knows, by id, in the default order of priority.
QStringList allSidecarProviders();
// What settles a disagreement between two sidecars of a photo (a rating of 4 in one, 2 in the other): empty, the default, means
// the most recently written sidecar wins; otherwise the id of the one reader to trust, for a person whose main cataloguer it is.
QString preferredSidecar();
void setPreferredSidecar(const QString& id);

void saveSidecarProviders(const QStringList& providers);
// Whether the watched folders of the open catalog are read again, in the background, each time the program starts.
// Off by default: reading the library is something the person asks for.
bool autoIndexUpdate();
void setAutoIndexUpdate(bool on);
// The choices saved by the last window, for a pass that opens none ("Update the index"): `catalog` is where it writes.
IndexRequest savedIndexRequest(const QString& catalog);

}  // namespace sillage::app

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
//
// The libraries other programs keep in their own database (digiKam, darktable, Lightroom Classic): where each one is
// found, what the person chose, and the block of a window that shows that choice. The three are handled the same way, so
// they are written once: the indexing window and the settings both show these blocks, over the same saved choices.
#pragma once

#include <QList>
#include <QString>
#include <QStringList>
#include <QWidget>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;

namespace sillage::app {

struct LibraryBase {
    QString key;       // the start of its saved settings and object names: "digikam", "darktable", "lightroom"
    QString provider;  // its id in the engine: "digikam", "darktable-db", "lightroom"
    QString name;      // as a person writes it
    QString file;      // what its base file looks like, for the file window
};
const QList<LibraryBase>& libraryBases();
const LibraryBase& libraryBase(const QString& key);

// The base found on this computer, or empty. digiKam says where it is in its own configuration; darktable keeps it next to
// its settings; Lightroom Classic proposes "Pictures/Lightroom" (the catalog written last, when there are several).
// `places` lets a test point elsewhere: digikamrc files, darktable configuration folders, Lightroom catalog folders.
QString detectedBase(const QString& key, const QStringList& places = QStringList());

// What both windows show and write: the box, and the base (the one chosen, else the one found).
bool baseEnabled(const QString& key);
QString baseChoice(const QString& key);
// What was found is not kept as a choice (it is looked for again next time); only a base the person typed or picked is.
void saveBaseChoice(const QString& key, bool on, const QString& base);
// The base to read: empty when the box is off or the file is gone.
QString savedBase(const QString& key);
// Folders that are not where the base says: one "FROM=TO" per line (FROM as the program writes it, TO the folder here),
// kept as the person typed it; the lines without a "=" are left out of what is handed to the engine.
QString baseRootsText(const QString& key);
void saveBaseRootsText(const QString& key, const QString& text);
QStringList rootLines(const QString& text);

// One program's block: the box, then, once it is ticked, the file, what is known of it, and the folders to place.
class LibraryBaseBox : public QWidget {
    Q_OBJECT
public:
    explicit LibraryBaseBox(const QString& key, QWidget* parent = nullptr);

    QString key() const { return base_.key; }
    bool isTicked() const;
    QString path() const;
    QString rootsText() const;
    // Why Start cannot go on (ticked, and no file there); empty when it can.
    QString problem() const;
    // Keeps what the block shows. A box ticked without a file is kept unticked.
    void save() const;
    // For the pictures of the help: an invented base, shown as found, in place of the owner's.
    void showAsFound(const QString& path);

protected:
    void changeEvent(QEvent* event) override;

private:
    void retranslate();
    void choose();
    void refresh();

    const LibraryBase base_;
    QCheckBox* box_ = nullptr;
    QLineEdit* path_ = nullptr;
    QPushButton* button_ = nullptr;
    QLabel* state_ = nullptr;
    QPlainTextEdit* roots_ = nullptr;
};

}  // namespace sillage::app

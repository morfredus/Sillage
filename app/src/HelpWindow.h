// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The help: topics on the left, the text with its screenshots on the right. The pages are HTML files embedded in the
// program, one per language (`help/help_<code>.html`), English when a language has none.
#pragma once

#include <QDialog>

class QListWidget;
class QTextBrowser;

namespace sillage::app {

class HelpWindow : public QDialog {
    Q_OBJECT
public:
    explicit HelpWindow(QWidget* parent = nullptr);
    // Scrolls to a topic: "start", "catalogs", "indexing", "folders", "filters", "counts", "cross", "quality", "compare",
    // "settings", "filemanager".
    void showTopic(const QString& id);
    // Topic ids in reading order (the test checks each has its section in every page).
    static QStringList topicIds();

protected:
    void changeEvent(QEvent* event) override;

private:
    void retranslate();
    void load();

    QListWidget* topics_ = nullptr;
    QTextBrowser* page_ = nullptr;
};

}  // namespace sillage::app

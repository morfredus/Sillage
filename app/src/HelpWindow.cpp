// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "HelpWindow.h"

#include <QCoreApplication>
#include <QEvent>
#include <QFile>
#include <QHBoxLayout>
#include <QListWidget>
#include <QSplitter>
#include <QTextBrowser>
#include <QUrl>

#include "Languages.h"

namespace sillage::app {

namespace {
// Reading order. The titles are translated like any text of the program.
struct Topic { const char* id; const char* title; };
const Topic kTopics[] = {
    {"start", QT_TRANSLATE_NOOP("HelpWindow", "Getting started")},
    {"catalogs", QT_TRANSLATE_NOOP("HelpWindow", "Catalogs")},
    {"indexing", QT_TRANSLATE_NOOP("HelpWindow", "Indexing photos")},
    {"folders", QT_TRANSLATE_NOOP("HelpWindow", "Watched folders")},
    {"filters", QT_TRANSLATE_NOOP("HelpWindow", "Filters")},
    {"counts", QT_TRANSLATE_NOOP("HelpWindow", "Counts")},
    {"cross", QT_TRANSLATE_NOOP("HelpWindow", "Cross table")},
    {"quality", QT_TRANSLATE_NOOP("HelpWindow", "Data quality")},
    {"compare", QT_TRANSLATE_NOOP("HelpWindow", "Comparison")},
    {"settings", QT_TRANSLATE_NOOP("HelpWindow", "Settings")},
    {"filemanager", QT_TRANSLATE_NOOP("HelpWindow", "Right-click menu")},
};
}  // namespace

QStringList HelpWindow::topicIds() {
    QStringList ids;
    for (const Topic& t : kTopics) ids << QString::fromLatin1(t.id);
    return ids;
}

HelpWindow::HelpWindow(QWidget* parent) : QDialog(parent) {
    setSizeGripEnabled(true);
    resize(980, 680);
    topics_ = new QListWidget;
    topics_->setMaximumWidth(220);
    page_ = new QTextBrowser;
    page_->setOpenExternalLinks(true);
    auto* split = new QSplitter;
    split->addWidget(topics_);
    split->addWidget(page_);
    split->setStretchFactor(1, 1);
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(split);
    connect(topics_, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row >= 0) page_->scrollToAnchor(topics_->item(row)->data(Qt::UserRole).toString());
    });
    retranslate();
}

void HelpWindow::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && topics_) retranslate();
    QDialog::changeEvent(event);
}

void HelpWindow::retranslate() {
    setWindowTitle(tr("Help"));
    const QString keep = topics_->currentItem() ? topics_->currentItem()->data(Qt::UserRole).toString() : QString();
    topics_->blockSignals(true);
    topics_->clear();
    for (const Topic& t : kTopics) {
        auto* item = new QListWidgetItem(QCoreApplication::translate("HelpWindow", t.title));
        item->setData(Qt::UserRole, QString::fromLatin1(t.id));
        topics_->addItem(item);
        if (keep == QLatin1String(t.id)) topics_->setCurrentItem(item);
    }
    topics_->blockSignals(false);
    load();
}

// The page of the language in use, else the English one.
void HelpWindow::load() {
    QString file = QStringLiteral(":/help/help_%1.html").arg(initialLanguage());
    if (!QFile::exists(file)) file = QStringLiteral(":/help/help_en.html");
    page_->setSource(QUrl(QStringLiteral("qrc") + file));
}

void HelpWindow::showTopic(const QString& id) {
    for (int i = 0; i < topics_->count(); ++i) {
        if (topics_->item(i)->data(Qt::UserRole).toString() == id) {
            topics_->setCurrentRow(i);
            return;
        }
    }
}

}  // namespace sillage::app

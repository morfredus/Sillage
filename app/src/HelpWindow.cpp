// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "HelpWindow.h"

#include <QCheckBox>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QEvent>
#include <QFile>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPixmap>
#include <QScreen>
#include <QScrollArea>
#include <QSplitter>
#include <QTextBrowser>
#include <QUrl>
#include <QVBoxLayout>

#include "Languages.h"

namespace sillage::app {

namespace {
// Reading order. The titles are translated like any text of the program.
struct Topic { const char* id; const char* title; };
const Topic kTopics[] = {
    {"start", QT_TRANSLATE_NOOP("HelpWindow", "Getting started")},
    {"menus", QT_TRANSLATE_NOOP("HelpWindow", "Menus and shortcuts")},
    {"catalogs", QT_TRANSLATE_NOOP("HelpWindow", "Catalogs")},
    {"indexing", QT_TRANSLATE_NOOP("HelpWindow", "Indexing photos")},
    {"folders", QT_TRANSLATE_NOOP("HelpWindow", "Watched folders")},
    {"filters", QT_TRANSLATE_NOOP("HelpWindow", "Filters")},
    {"counts", QT_TRANSLATE_NOOP("HelpWindow", "Counts")},
    {"cross", QT_TRANSLATE_NOOP("HelpWindow", "Cross table")},
    {"profile", QT_TRANSLATE_NOOP("HelpWindow", "Profile")},
    {"quality", QT_TRANSLATE_NOOP("HelpWindow", "Data quality")},
    {"files", QT_TRANSLATE_NOOP("HelpWindow", "Files")},
    {"compare", QT_TRANSLATE_NOOP("HelpWindow", "Comparison")},
    {"contexts", QT_TRANSLATE_NOOP("HelpWindow", "Contexts from keywords")},
    {"settings", QT_TRANSLATE_NOOP("HelpWindow", "Settings")},
    {"filemanager", QT_TRANSLATE_NOOP("HelpWindow", "Right-click menu")},
};

// A screenshot at its real size, in a window of its own: the help page shows it reduced to fit the text column, where
// the small letters of the program cannot be read. "Fit to window" gives the whole picture on a small screen.
class ScreenshotViewer : public QDialog {
public:
    ScreenshotViewer(const QPixmap& shot, QWidget* parent) : QDialog(parent), shot_(shot) {
        setWindowTitle(QCoreApplication::translate("HelpWindow", "Screenshot"));
        setSizeGripEnabled(true);
        label_ = new QLabel;
        label_->setAlignment(Qt::AlignCenter);
        area_ = new QScrollArea;
        area_->setAlignment(Qt::AlignCenter);
        area_->setWidget(label_);
        fit_ = new QCheckBox(QCoreApplication::translate("HelpWindow", "Fit to window"));
        auto* layout = new QVBoxLayout(this);
        layout->addWidget(area_, 1);
        layout->addWidget(fit_, 0, Qt::AlignLeft);
        connect(fit_, &QCheckBox::toggled, this, [this] { refresh(); });
        // At most 90% of the screen: a larger picture scrolls.
        const QRect room = (parent ? parent->screen() : QGuiApplication::primaryScreen())->availableGeometry();
        resize(qMin(shot_.width() + 40, room.width() * 9 / 10), qMin(shot_.height() + 80, room.height() * 9 / 10));
        refresh();
    }

protected:
    void resizeEvent(QResizeEvent* event) override {
        QDialog::resizeEvent(event);
        if (fit_ && fit_->isChecked()) refresh();
    }

private:
    void refresh() {
        const QPixmap shown = fit_->isChecked()
            ? shot_.scaled(area_->viewport()->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation) : shot_;
        label_->setPixmap(shown);
        label_->resize(shown.size());
    }

    QPixmap shot_;
    QLabel* label_ = nullptr;
    QScrollArea* area_ = nullptr;
    QCheckBox* fit_ = nullptr;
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
    // The links are handled here: "zoom:<image>" opens a screenshot at full size, any other link goes to the browser.
    page_->setOpenLinks(false);
    connect(page_, &QTextBrowser::anchorClicked, this, [this](const QUrl& url) {
        if (url.scheme() != QLatin1String("zoom")) {
            QDesktopServices::openUrl(url);
            return;
        }
        const QPixmap shot(QStringLiteral(":/help/") + url.path());
        if (!shot.isNull()) ScreenshotViewer(shot, this).exec();
    });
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

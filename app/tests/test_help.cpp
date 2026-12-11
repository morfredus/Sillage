// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The help pages: every topic has its section in every language, every screenshot a page points to exists, and
// every page a language has also exists in English (the fallback).
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QTextBrowser>
#include <QTimer>

#include "HelpWindow.h"
#include "check.h"

using namespace sillage::app;

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    const QDir help(QStringLiteral(SILLAGE_APP_DIR "/help"));
    const QStringList pages = help.entryList({QStringLiteral("help_*.html")}, QDir::Files);
    CHECK(pages.contains(QStringLiteral("help_en.html")));
    CHECK(pages.contains(QStringLiteral("help_fr.html")));
    for (const QString& page : pages) {
        QFile file(help.filePath(page));
        CHECK(file.open(QIODevice::ReadOnly));
        const QString html = QString::fromUtf8(file.readAll());
        for (const QString& topic : HelpWindow::topicIds()) {
            CHECK_MSG(html.contains(QStringLiteral("id=\"%1\"").arg(topic)), (page + " lacks the topic " + topic).toStdString());
        }
        int images = 0;
        QRegularExpressionMatchIterator it = QRegularExpression(QStringLiteral("<img[^>]*src=\"([^\"]+)\"")).globalMatch(html);
        while (it.hasNext()) {
            const QString src = it.next().captured(1);
            ++images;
            CHECK_MSG(QFileInfo::exists(help.filePath(src)), (page + " points to a missing image " + src).toStdString());
            // The text of a screenshot is in the page's language: an English page must not show a French one.
            const QString lang = page.mid(5, page.size() - 10);
            CHECK_MSG(src.contains("/" + lang + "/"), (page + " shows " + src + ", an image of another language").toStdString());
        }
        CHECK_MSG(images >= 6, (page + " has too few screenshots").toStdString());
        CHECK(!html.contains(QChar(0x2014)) && !html.contains(QChar(0x2013)));   // no em or en dash
    }

    // A click on a screenshot opens it at full size in a window of its own (the dialog is modal: a timer closes it).
    HelpWindow window;
    window.show();
    auto* page = window.findChild<QTextBrowser*>();
    CHECK(page != nullptr);
    bool opened = false;
    QTimer::singleShot(300, [&] {
        QWidget* viewer = QApplication::activeModalWidget();
        opened = viewer != nullptr;
        // The picture is 1100 pixels wide: the window shows it at its real size, much larger than the help's column.
        if (viewer) CHECK(viewer->width() > 700);
        if (viewer) viewer->close();
    });
    if (page) emit page->anchorClicked(QUrl(QStringLiteral("zoom:img/en/counts.png")));
    CHECK(opened);
    return TEST_RESULT();
}

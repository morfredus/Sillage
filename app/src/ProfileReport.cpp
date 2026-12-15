// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "ProfileReport.h"

#include <memory>
#include <vector>

#include <QAbstractTextDocumentLayout>
#include <QBuffer>
#include <QFile>
#include <QFont>
#include <QGuiApplication>
#include <QImage>
#include <QMarginsF>
#include <QPageSize>
#include <QPainter>
#include <QPalette>
#include <QPdfWriter>
#include <QTextDocument>
#include <QUrl>

namespace sillage::app {

namespace {

const char* const kAccent = "#2f6fa3";   // the blue of the bars, the headings and the band
const char* const kInk = "#1f2933";
const char* const kMuted = "#6b7280";
const char* const kBand = "#eaf1f8";
constexpr int kDpi = 150;  // the resolution of the page; an image width in a text document counts in pixels of 96 per inch

// The same plain sans-serif on every machine, whatever font the person chose for the window.
QFont pageFont() {
    QFont font;
    font.setFamilies({QStringLiteral("Segoe UI"), QStringLiteral("Noto Sans"), QStringLiteral("DejaVu Sans"), QStringLiteral("Arial")});
    font.setStyleHint(QFont::SansSerif);
    return font;
}

// A chart on its own image, on white, in the colours of the page: the window's theme (dark, say) has no say on paper.
QImage chartImage(const QVector<Bar>& bars, int width) {
    QPalette palette;
    palette.setColor(QPalette::Base, Qt::white);
    palette.setColor(QPalette::Text, QColor(kInk));
    palette.setColor(QPalette::Highlight, QColor(kAccent));
    QFont font = pageFont();
    font.setPixelSize(16);
    const BarLayout layout = layoutBars(QRect(0, 0, width, 0), QFontMetrics(font), bars);
    QImage image(width, layout.height, QImage::Format_RGB32);
    image.fill(Qt::white);
    QPainter painter(&image);
    painter.setFont(font);
    paintBars(painter, QRect(0, 0, width, layout.height), palette, bars);
    return image;
}

}  // namespace

int writeProfilePdf(const QString& path, const ReportInfo& info, const QVector<ReportBlock>& blocks, QString* error) {
    QPdfWriter pdf(path);
    pdf.setPageSize(QPageSize(QPageSize::A4));
    pdf.setPageMargins(QMarginsF(16, 14, 16, 12), QPageLayout::Millimeter);
    pdf.setResolution(kDpi);
    pdf.setTitle(info.title + QStringLiteral(" - ") + info.catalog);
    pdf.setCreator(info.program);

    QFont base = pageFont();
    base.setPointSizeF(10);
    const int footer = 36;  // device pixels (150 per inch): a line and a short sentence
    const double width = pdf.width(), height = pdf.height() - footer;

    // The page is a list of units, each its own small document: the banner, a heading with the piece that follows it, a
    // paragraph, a chart with its caption and its note. A unit that does not fit in what is left of a page starts the next one, so a heading is never left
    // alone at the foot of a page and a chart is never cut.
    std::vector<std::unique_ptr<QTextDocument>> units;
    std::vector<bool> startsSection;
    int chartCount = 0;
    const auto newUnit = [&]() {
        auto doc = std::make_unique<QTextDocument>();
        doc->documentLayout()->setPaintDevice(&pdf);
        doc->setDefaultFont(base);
        doc->setDocumentMargin(0);
        doc->setTextWidth(width);
        return doc;
    };
    struct Pending {
        QString html;
        QVector<std::pair<QString, QImage>> images;
        bool section = false;
    };
    std::vector<Pending> pending;
    const auto piece = [&](const ReportBlock& b, Pending& into) {
        switch (b.kind) {
            case ReportBlock::Kind::Text:
                into.html += QStringLiteral("<p style=\"margin-top:5px;margin-bottom:3px\">%1</p>").arg(b.html);
                break;
            case ReportBlock::Kind::Note:
                into.html += QStringLiteral("<p style=\"margin-top:2px;margin-bottom:6px;color:%1;font-size:8.5pt\">%2</p>").arg(kMuted, b.html);
                break;
            case ReportBlock::Kind::Chart: {
                if (b.bars.isEmpty()) break;
                const QString name = QStringLiteral("chart%1").arg(++chartCount);
                into.images.append({name, chartImage(b.bars, 900)});
                into.html += QStringLiteral("<p style=\"margin-top:2px;margin-bottom:4px\"><img src=\"%1\" width=\"%2\"></p>")
                                 .arg(name).arg(static_cast<int>(width * 96.0 / kDpi));
                break;
            }
            case ReportBlock::Kind::Heading:
                break;
        }
    };

    Pending banner;
    banner.html = QStringLiteral("<table width=\"100%\" cellpadding=\"14\" cellspacing=\"0\" style=\"background-color:%1\"><tr><td>"
                                 "<span style=\"color:#cfe0ef;font-size:9pt\">SILLAGE</span><br>"
                                 "<span style=\"color:white;font-size:22pt\"><b>%2</b></span><br>"
                                 "<span style=\"color:#e6eef6;font-size:11pt\">%3</span><br>"
                                 "<span style=\"color:#cfe0ef;font-size:9pt\">%4</span>"
                                 "</td></tr></table>"
                                 "<p style=\"margin-top:8px;margin-bottom:6px;color:%5;font-size:9pt\">%6</p>")
                      .arg(kAccent, info.title.toHtmlEscaped(), info.catalog.toHtmlEscaped(), info.date.toHtmlEscaped(), kMuted, info.scope.toHtmlEscaped());
    pending.push_back(banner);
    // What belongs together on a page: the caption of a chart, the chart, and the note that says what it stands on.
    const auto group = [&](int& i, Pending& unit) {
        using Kind = ReportBlock::Kind;
        const auto is = [&](int k, Kind kind) { return k < blocks.size() && blocks[k].kind == kind; };
        if (is(i, Kind::Text) && is(i + 1, Kind::Chart)) piece(blocks[i++], unit);
        piece(blocks[i], unit);
        if (blocks[i].kind == Kind::Chart && is(i + 1, Kind::Note)) piece(blocks[++i], unit);
    };
    for (int i = 0; i < blocks.size(); ++i) {
        Pending unit;
        if (blocks[i].kind == ReportBlock::Kind::Heading) {
            unit.section = true;
            unit.html = QStringLiteral("<table width=\"100%\" cellpadding=\"5\" cellspacing=\"0\" style=\"background-color:%1\"><tr><td>"
                                       "<span style=\"color:%2;font-size:13pt\"><b>%3</b></span></td></tr></table>")
                            .arg(kBand, kAccent, blocks[i].html.toHtmlEscaped());
            if (i + 1 < blocks.size() && blocks[i + 1].kind != ReportBlock::Kind::Heading) {
                ++i;
                group(i, unit);
            }
        } else {
            group(i, unit);
        }
        if (!unit.html.isEmpty()) pending.push_back(std::move(unit));
    }
    for (Pending& u : pending) {
        auto made = newUnit();
        for (const auto& image : u.images) made->addResource(QTextDocument::ImageResource, QUrl(image.first), image.second);
        made->setHtml(QStringLiteral("<body style=\"color:%1\">%2</body>").arg(kInk, u.html));
        units.push_back(std::move(made));
        startsSection.push_back(u.section);
    }

    // Where each unit goes: the page, the height from the top, and the part of the unit (one only, unless it is taller than a page).
    struct Slice {
        std::size_t unit;
        double from, to;  // the part of the unit, in device pixels from its top
        int page;
        double top;       // where it is drawn on the page
    };
    std::vector<Slice> slices;
    int page = 0;
    double y = 0;
    for (std::size_t i = 0; i < units.size(); ++i) {
        const double h = units[i]->size().height();
        const double gap = startsSection[i] && y > 0 ? 28 : 6;
        if (y > 0 && y + gap + h > height) {
            ++page;
            y = 0;
        } else if (y > 0) {
            y += gap;
        }
        double from = 0;
        while (h - from > height - y + 0.5) {  // taller than what is left: the rest goes on the next pages
            slices.push_back({i, from, from + (height - y), page, y});
            from += height - y;
            ++page;
            y = 0;
        }
        slices.push_back({i, from, h, page, y});
        y += h - from;
    }
    const int pages = page + 1;

    QPainter painter;
    if (!painter.begin(&pdf)) {
        if (error) *error = QStringLiteral("cannot write %1").arg(path);
        return 0;
    }
    QFont footerFont = base;
    footerFont.setPointSizeF(8);
    std::size_t next = 0;
    for (int p = 0; p < pages; ++p) {
        if (p > 0) pdf.newPage();
        for (; next < slices.size() && slices[next].page == p; ++next) {
            const Slice& sl = slices[next];
            painter.save();
            painter.setClipRect(QRectF(0, sl.top, width, sl.to - sl.from));
            painter.translate(0, sl.top - sl.from);
            units[sl.unit]->drawContents(&painter, QRectF(0, sl.from, width, sl.to - sl.from));
            painter.restore();
        }
        // The footer: a thin line, the program and the catalog on the left, the page on the right.
        painter.setPen(QPen(QColor(kBand), 2));
        painter.drawLine(0, static_cast<int>(height) + 4, pdf.width(), static_cast<int>(height) + 4);
        painter.setPen(QColor(kMuted));
        painter.setFont(footerFont);
        const QRect line(0, static_cast<int>(height) + 6, pdf.width(), footer - 6);
        painter.drawText(line, Qt::AlignLeft | Qt::AlignVCenter, info.program + QStringLiteral("  -  ") + info.catalog);
        painter.drawText(line, Qt::AlignRight | Qt::AlignVCenter, info.pageFormat.arg(p + 1).arg(pages));
    }
    painter.end();
    return pages;
}

}  // namespace sillage::app

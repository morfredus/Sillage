// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "GearView.h"

#include <algorithm>
#include <cmath>

#include <QEvent>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QTableWidget>
#include <QVBoxLayout>

namespace sillage::app {

namespace {

constexpr int kColumns = 11;
// The contexts come third: they are what gives the other figures a meaning, so they are seen without scrolling.
constexpr int kShots = 1, kContexts = 2;
constexpr int kNameWidth = 210, kContextsWidth = 250;  // long names and lists are cut there, the tooltip has them whole
constexpr std::size_t kContextsShown = 3;  // in the cell; the tooltip and the CSV file give them all

QString whole(std::size_t n) { return QLocale().toString(static_cast<qulonglong>(n)); }

QString percent(double share) { return QLocale().toString(100.0 * share, 'f', 0) + QLocale().percent(); }

// A dash stands for "not stated": no data, a prime lens, or too few shots. Never a zero.
QString orDash(const QString& text) { return text.isEmpty() ? QStringLiteral("-") : text; }

QString share(const Stat& s) { return s.value ? percent(*s.value) : QString(); }

QString mm(double v) { return QLocale().toString(static_cast<qlonglong>(std::llround(v))); }

}  // namespace

GearView::GearView(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    warning_ = new QLabel;
    warning_->setWordWrap(true);
    warning_->setTextFormat(Qt::RichText);
    layout->addWidget(warning_);
    coverage_ = new QLabel;
    coverage_->setWordWrap(true);
    QFont strong = coverage_->font();
    strong.setBold(true);
    coverage_->setFont(strong);
    layout->addWidget(coverage_);
    table_ = new QTableWidget(0, kColumns);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->verticalHeader()->setVisible(false);
    layout->addWidget(table_, 1);
    caption_ = new QLabel;
    caption_->setWordWrap(true);
    layout->addWidget(caption_);
    retranslate();
}

void GearView::show(const Engine* engine, const Filter& filter) {
    engine_ = engine;
    filter_ = filter;
    refresh();
}

void GearView::retranslate() {
    // Two-line headers keep the number columns narrow.
    QStringList headers = {tr("Lens"), tr("Shots"), tr("Contexts"), tr("Focal lengths (mm)"), tr("Most used"), tr("At shortest"),
                           tr("At longest"), tr("Last used"), tr("Edited"), tr("Rating"), tr("Cropped")};
    for (QString& h : headers)
        if (const auto space = h.indexOf(QLatin1Char(' ')); space > 0) h[space] = QLatin1Char('\n');
    table_->setHorizontalHeaderLabels(headers);
    const QStringList warnings = {
        tr("<b>Lenses only.</b> Choosing a camera body is a matter of feel (brand, ergonomics, grip, viewfinder...), which no photo records."),
        tr("<b>No advice.</b> These figures describe past photos. They do not say what to buy, sell or keep: a lens used rarely may be the "
           "one that makes the photos that matter most."),
        tr("<b>Only what the photos show.</b> A lens that was never used is not listed, and nothing says why a lens stayed at home."),
        tr("<b>A peak is not always a choice.</b> A prime lens imposes its focal length, and so do the two ends of a zoom. Many shots at the "
           "longest end may mean a wish to reach further, or simply a liking for that focal length: the figures cannot tell."),
        tr("<b>Keywords make the difference.</b> Contexts say what a lens is used for. They come from the keywords of the photos (or from "
           "folder context files). The more keywords are filled in, the more this page means; without them, it only counts."),
    };
    warning_->setText(QStringLiteral("<ul style=\"margin:0\"><li>") + warnings.join(QStringLiteral("</li><li>")) + QStringLiteral("</li></ul>"));
    refresh();
}

void GearView::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && table_) retranslate();
    QWidget::changeEvent(event);
}

void GearView::refresh() {
    exported_.clear();
    table_->setRowCount(0);
    coverage_->clear();
    if (!engine_ || !engine_->dataset()) {
        caption_->setText(tr("Open a catalog (File, Open catalog) to start."));
        return;
    }
    const Gear g = engine_->gear(filter_);
    if (g.shotsWithLens == 0) {
        caption_->setText(tr("No shot of the selection names its lens."));
        return;
    }
    const double covered = static_cast<double>(g.shotsWithContext) / static_cast<double>(g.shotsWithLens);
    if (g.shotsWithContext == 0) {
        coverage_->setText(tr("No shot has a context yet, so nothing here says what a lens is used for. Add keywords to the photos, then "
                              "define contexts in the Contexts tab."));
    } else {
        coverage_->setText(tr("Contexts are known for %1 of the %2 shots that name their lens (%3). The context column speaks of those only.")
                               .arg(whole(g.shotsWithContext), whole(g.shotsWithLens), percent(covered)));
    }

    QVariantList header;
    for (int c = 0; c < kColumns; ++c) header << table_->horizontalHeaderItem(c)->text().replace(QLatin1Char('\n'), QLatin1Char(' '));
    exported_.append(header);
    table_->setRowCount(static_cast<int>(g.lenses.size()));
    for (std::size_t i = 0; i < g.lenses.size(); ++i) {
        const LensReview& r = g.lenses[i];
        QString range;
        if (r.shortest) range = *r.shortest == *r.longest ? mm(*r.shortest) : mm(*r.shortest) + QStringLiteral(" - ") + mm(*r.longest);
        const QString rating = r.rating.value ? tr("%1 (%2 rated)").arg(QLocale().toString(*r.rating.value, 'f', 1), whole(r.rating.known)) : QString();
        const QString cropped = r.cropKnown > 0 ? tr("%1 of %2").arg(whole(r.cropped), whole(r.cropKnown)) : QString();
        QStringList contexts;
        for (const LensContext& c : r.contexts)
            contexts << tr("%1: %2 of %3").arg(QString::fromStdString(c.context), whole(c.shots), whole(c.contextShots));
        QString shown = contexts.mid(0, static_cast<int>(kContextsShown)).join(QStringLiteral(", "));
        if (r.contexts.size() > kContextsShown) shown += tr(", and %1 more").arg(r.contexts.size() - kContextsShown);

        const QStringList cells = {QString::fromStdString(r.lens), whole(r.shots), shown, range, r.mostUsed ? mm(*r.mostUsed) : QString(),
                                   share(r.atShortest), share(r.atLongest), QString::fromStdString(r.lastMonth), share(r.edited), rating,
                                   cropped};
        const int row = static_cast<int>(i);
        QVariantList line;
        for (int c = 0; c < kColumns; ++c) {
            auto* item = new QTableWidgetItem(orDash(cells[c]));
            if (c != 0 && c != kContexts) item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            if (c == 0) item->setToolTip(cells[c]);
            if (c == kContexts && !contexts.isEmpty()) item->setToolTip(contexts.join(QLatin1Char('\n')));
            table_->setItem(row, c, item);
            line << (c == kContexts ? contexts.join(QStringLiteral(", ")) : cells[c]);
        }
        line[kShots] = static_cast<qlonglong>(r.shots);
        exported_.append(line);
    }
    table_->resizeColumnsToContents();
    table_->setColumnWidth(0, std::min(table_->columnWidth(0), kNameWidth));
    table_->setColumnWidth(kContexts, std::min(table_->columnWidth(kContexts), kContextsWidth));
    caption_->setText(tr("A RAW, its JPEG twin and the copies saved by digiKam are one shot. \"At shortest\" and \"At longest\": share of the "
                         "shots of a zoom made at the shortest and longest focal length seen in the photos, from 30 shots. Edited, rating and "
                         "crop are stated only where the sidecars say so. Contexts read \"Portrait: 12 of 40\": 12 of the 40 portrait shots "
                         "were made with this lens. Focal lengths are the real ones; a phone gathers several lenses under one name and can read "
                         "as a zoom."));
}

}  // namespace sillage::app

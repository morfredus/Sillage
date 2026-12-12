// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "ProfileView.h"

#include <QCoreApplication>
#include <QEvent>
#include <QLabel>
#include <QLocale>
#include <QScrollArea>
#include <QVBoxLayout>

#include "BarChart.h"
#include "Labels.h"

namespace sillage::app {

namespace {

QString count(std::size_t n) { return QLocale().toString(static_cast<qulonglong>(n)); }

QLabel* text(const QString& body, bool muted = false) {
    auto* label = new QLabel(body);
    label->setWordWrap(true);
    label->setTextFormat(Qt::RichText);
    if (muted) label->setForegroundRole(QPalette::PlaceholderText);
    return label;
}

QLabel* heading(const QString& title) {
    auto* label = new QLabel(QStringLiteral("<h3>%1</h3>").arg(title.toHtmlEscaped()));
    return label;
}

// "known on 8 of 12 shots": what a distribution stands on, so a share is never read as being over every shot.
QString standsOn(const Counts& c) {
    return QCoreApplication::translate("sillage::app::ProfileView", "Known on %1 of %2 shots, missing on %3, unreadable on %4.")
        .arg(count(c.known), count(c.total), count(c.absent), count(c.unusable));
}

QString weekdayName(const std::string& key) {
    static const char* const keys[7] = {"mon", "tue", "wed", "thu", "fri", "sat", "sun"};
    for (int i = 0; i < 7; ++i)
        if (key == keys[i]) return QLocale().dayName(i + 1, QLocale::ShortFormat);
    return QString::fromStdString(key);
}

// How a row of the engine is named on a chart.
enum class Kind { Plain, Month, Weekday, Hour };
QVector<Bar> barsOf(const Counts& c, Dim dim, Kind kind = Kind::Plain) {
    QVector<Bar> out;
    for (const CountRow& r : c.rows) {
        QString label = QString::fromStdString(r.label);
        if (kind == Kind::Month) label = categoryLabel(Dim::Month, r.label);
        else if (kind == Kind::Weekday) label = weekdayName(r.label);
        else if (kind == Kind::Hour) label += QStringLiteral(" h");
        else label = categoryLabel(dim, r.label);
        out.append({label, static_cast<qint64>(r.count)});
    }
    return out;
}

BarChart* chart(QVector<Bar> bars) {
    auto* c = new BarChart;
    c->setBars(std::move(bars));
    return c;
}

// The years a piece of equipment was used in: "2019-2024", or the single year.
QString years(const GearSpan& g) {
    if (g.firstYear == 0) return {};
    return g.firstYear == g.lastYear ? QString::number(g.firstYear) : QStringLiteral("%1-%2").arg(g.firstYear).arg(g.lastYear);
}

QVector<Bar> gearBars(const std::vector<GearSpan>& gear) {
    QVector<Bar> out;
    for (const GearSpan& g : gear) {
        const QString y = years(g);
        out.append({y.isEmpty() ? QString::fromStdString(g.label) : QStringLiteral("%1 (%2)").arg(QString::fromStdString(g.label), y),
                    static_cast<qint64>(g.shots)});
    }
    return out;
}

QString percent(const Stat& s) {
    return s.value ? QLocale().toString(*s.value * 100, 'f', 0) + QLocale().percent() : QCoreApplication::translate("sillage::app::ProfileView", "no data");
}

}  // namespace

ProfileView::ProfileView(QWidget* parent) : QWidget(parent) {
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    auto* area = new QScrollArea;
    area->setWidgetResizable(true);
    area->setFrameShape(QFrame::NoFrame);
    content_ = new QWidget;
    contentLayout_ = new QVBoxLayout(content_);
    area->setWidget(content_);
    outer->addWidget(area);
    refresh();
}

void ProfileView::show(const Engine* engine, const Filter& filter) {
    engine_ = engine;
    filter_ = filter;
    refresh();
}

void ProfileView::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && contentLayout_) refresh();
    QWidget::changeEvent(event);
}

void ProfileView::refresh() {
    while (QLayoutItem* item = contentLayout_->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    if (!engine_ || !engine_->dataset()) {
        contentLayout_->addWidget(text(tr("Open a catalog (File, Open catalog) to start.")));
        contentLayout_->addStretch(1);
        return;
    }
    const Profile p = engine_->profile(filter_);
    auto add = [this](QWidget* w) { contentLayout_->addWidget(w); };

    add(text(tr("<b>%1 shots</b> analysed (%2 files; a RAW and its JPEG count as one shot).").arg(count(p.shots), count(p.photos))));
    add(text(tr("This page describes a practice from the metadata. It shows what is there, how often and how concentrated, and "
                "leaves the reading to the photographer: it never says what a person is like."), true));
    if (p.shots == 0) {
        contentLayout_->addStretch(1);
        return;
    }

    // Rhythm
    add(heading(tr("Rhythm")));
    add(text(tr("%1 days with at least one shot; %2 shots on such a day (median).")
                 .arg(count(p.activeDays), p.shotsPerActiveDay.value ? formatMeasure(Measure::Count, *p.shotsPerActiveDay.value) : tr("no data"))));
    add(text(tr("By year")));
    add(chart(barsOf(p.byYear, Dim::Year)));
    add(text(tr("By month of the year, all years together")));
    add(chart(barsOf(p.byMonth, Dim::Month, Kind::Month)));
    add(text(tr("By day of the week")));
    add(chart(barsOf(p.byWeekday, Dim::Year, Kind::Weekday)));
    add(text(tr("By hour of the day")));
    add(chart(barsOf(p.byHour, Dim::Year, Kind::Hour)));
    add(text(tr("Counted on the %1 shots with a known date.").arg(count(p.byYear.known)), true));

    // Technique
    add(heading(tr("Technique")));
    add(text(tr("Focal length: %1 (median), %2 in 35 mm equivalent<br>Aperture: %3<br>Shutter speed: %4<br>ISO: %5<br>Exposure compensation: %6")
                 .arg(statLabel(Measure::MedianFocalLength, p.focalLength), statLabel(Measure::MedianFocalLength35, p.focalLength35),
                      statLabel(Measure::MedianAperture, p.aperture), statLabel(Measure::MedianShutterSpeed, p.shutterSpeed),
                      statLabel(Measure::MedianIso, p.iso), statLabel(Measure::MedianExposureCompensation, p.exposureCompensation))));
    if (p.topFocalShare.value)
        add(text(tr("%1 of the shots with a known focal length were made at the three most used focal lengths; %2 focal lengths hold at least 2% of the shots each. "
                    "A high share is a habit, a low one a wide use of the range: neither is better.")
                     .arg(percent(p.topFocalShare), count(p.focalLengthsUsed))));
    QVector<Bar> top;
    for (const CountRow& r : p.topFocalLengths35) top.append({QString::fromStdString(r.label), static_cast<qint64>(r.count)});
    if (!top.isEmpty()) {
        add(text(tr("Most used focal lengths (35 mm equivalent)")));
        add(chart(top));
    }
    const struct { const char* title; const Counts* counts; } hist[] = {
        {QT_TR_NOOP("Focal length (real, by range)"), &p.focalLengths}, {QT_TR_NOOP("Aperture"), &p.apertures},
        {QT_TR_NOOP("Shutter speed"), &p.shutterSpeeds}, {QT_TR_NOOP("ISO"), &p.isos}, {QT_TR_NOOP("Exposure compensation"), &p.compensations}};
    for (const auto& h : hist) {
        add(text(tr(h.title)));
        add(chart(barsOf(*h.counts, Dim::Year)));
        add(text(standsOn(*h.counts), true));
    }

    // Habits
    add(heading(tr("Habits")));
    const struct { const char* title; const Counts* counts; Dim dim; } habits[] = {
        {QT_TR_NOOP("Exposure mode"), &p.exposureProgram, Dim::ExposureProgram}, {QT_TR_NOOP("Prime or zoom"), &p.lensKind, Dim::LensKind},
        {QT_TR_NOOP("Files of the shot"), &p.fileKind, Dim::FileKind}, {QT_TR_NOOP("Picture style"), &p.pictureStyle, Dim::PictureStyle}};
    for (const auto& h : habits) {
        add(text(tr(h.title)));
        add(chart(barsOf(*h.counts, h.dim)));
        add(text(standsOn(*h.counts), true));
    }
    if (!p.stylesByCamera.empty()) {
        add(text(tr("Picture styles, camera by camera")));
        QStringList lines;
        for (const CameraStyles& c : p.stylesByCamera) {
            QStringList styles;
            for (const CountRow& r : c.styles) styles << QStringLiteral("%1 (%2)").arg(QString::fromStdString(r.label), count(r.count));
            lines << QStringLiteral("<b>%1</b> (%2): %3")
                         .arg(QString::fromStdString(c.camera).toHtmlEscaped(), count(c.shots), styles.isEmpty() ? tr("no picture style recorded") : styles.join(QStringLiteral(", ")));
        }
        add(text(lines.join(QStringLiteral("<br>"))));
    }

    // Equipment
    add(heading(tr("Equipment")));
    add(text(tr("Cameras, with the years they were used in")));
    add(chart(gearBars(p.cameras)));
    add(text(tr("Lenses, with the years they were used in")));
    add(chart(gearBars(p.lenses)));

    // Development
    add(heading(tr("Development")));
    add(text(tr("Edited: %1 (%2)<br>Rejected: %3 (%4)<br>Picked: %5 (%6)<br>Average rating: %7")
                 .arg(percent(p.edited), knownText(p.edited), percent(p.rejected), knownText(p.rejected), percent(p.picked), knownText(p.picked),
                      statLabel(Measure::AverageRating, p.rating))));
    contentLayout_->addStretch(1);
}

}  // namespace sillage::app

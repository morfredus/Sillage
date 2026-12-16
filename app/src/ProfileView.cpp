// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "ProfileView.h"

#include <algorithm>
#include <functional>
#include <QComboBox>
#include <QCoreApplication>
#include <QEvent>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLocale>
#include <QPalette>
#include <QScrollArea>
#include <QTextDocumentFragment>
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

QVector<Bar> gearBars(const std::vector<GearSpan>& gear, bool cameras = false) {
    QVector<Bar> out;
    for (const GearSpan& g : gear) {
        const QString y = years(g);
        const QString name = cameras ? cameraLabel(g.label) : QString::fromStdString(g.label);
        out.append({y.isEmpty() ? name : QStringLiteral("%1 (%2)").arg(name, y),
                    static_cast<qint64>(g.shots)});
    }
    return out;
}

QString percentOf(double share) { return QLocale().toString(share * 100, 'f', 0) + QLocale().percent(); }

QString plain(const char* source) { return QCoreApplication::translate("sillage::app::ProfileView", source); }

QString percent(const Stat& s) {
    return s.value ? percentOf(*s.value) : QCoreApplication::translate("sillage::app::ProfileView", "no data");
}

// One figure of the engine as a sentence. The words are the program's; the engine only gives the figures.
QString sentence(const Observation& o) {
    const auto tr = [](const char* source) { return QCoreApplication::translate("sillage::app::ProfileView", source); };
    const QString shots = count(o.shots);
    const QString subject = QString::fromStdString(o.subject).toHtmlEscaped();
    if (o.kind == "aperture")
        return tr("The aperture used most is %1: %2 of the %3 shots with a known aperture.")
            .arg(formatMeasure(Measure::MedianAperture, o.value), percentOf(o.share), shots);
    if (o.kind == "zoom_ends")
        return tr("With the zoom %1, %2 of the %3 shots were made in the outer 15% of the range of focal lengths it was used at, at either end (about %4 if its use were even).")
            .arg(subject, percentOf(o.share), shots, percentOf(o.expected));
    if (o.kind == "season") {
        const int first = static_cast<int>(o.value);
        return tr("The three busiest months in a row are %1 to %2: %3 of the %4 shots with a known date (%5 if the shots were spread evenly over the year).")
            .arg(QLocale().monthName(first, QLocale::LongFormat), QLocale().monthName((first + 1) % 12 + 1, QLocale::LongFormat),
                 percentOf(o.share), shots, percentOf(o.expected));
    }
    if (o.kind == "weekend")
        return tr("%1 of the %2 shots with a known date were made on a Saturday or a Sunday (%3 if they were spread evenly over the week).")
            .arg(percentOf(o.share), shots, percentOf(o.expected));
    if (o.kind == "main_camera")
        return tr("%1 made %2 of the %3 shots with a known camera. Cameras holding at least 5% of the shots: %4.")
            .arg(subject, percentOf(o.share), shots, count(static_cast<std::size_t>(o.value)));
    return {};
}

// What moved between two periods, as a sentence: the engine gives the kind and the figures, the words are the program's.
QString sentence(const ProfileChange& c) {
    const QString shotsA = count(c.shotsBefore), shotsB = count(c.shotsAfter);
    const auto moved = [&](const char* source, const QString& a, const QString& b) {
        return plain(source).arg(a, shotsA, b, shotsB);
    };
    const QString from = QString::fromStdString(c.subjectBefore).toHtmlEscaped(), to = QString::fromStdString(c.subjectAfter).toHtmlEscaped();
    if (c.kind == "focal_length")
        return moved("The median focal length (35 mm equivalent) goes from %1 (%2 shots) to %3 (%4 shots).",
                     formatMeasure(Measure::MedianFocalLength35, c.before), formatMeasure(Measure::MedianFocalLength35, c.after));
    if (c.kind == "aperture")
        return moved("The median aperture goes from %1 (%2 shots) to %3 (%4 shots).", formatMeasure(Measure::MedianAperture, c.before),
                     formatMeasure(Measure::MedianAperture, c.after));
    if (c.kind == "iso")
        return moved("The median ISO goes from %1 (%2 shots) to %3 (%4 shots).", formatMeasure(Measure::MedianIso, c.before), formatMeasure(Measure::MedianIso, c.after));
    if (c.kind == "main_camera") return moved("The camera used most goes from %1 (%2 shots) to %3 (%4 shots).", from, to);
    if (c.kind == "main_lens") return moved("The lens used most goes from %1 (%2 shots) to %3 (%4 shots).", from, to);
    if (c.kind == "exposure_mode")
        return moved("The exposure mode used most goes from %1 (%2 shots) to %3 (%4 shots).", categoryLabel(Dim::ExposureProgram, c.subjectBefore),
                     categoryLabel(Dim::ExposureProgram, c.subjectAfter));
    if (c.kind == "edited")
        return plain("The share of edited shots goes from %1 (known on %2 shots) to %3 (known on %4 shots).")
            .arg(percentOf(c.before), shotsA, percentOf(c.after), shotsB);
    if (c.kind == "developed")
        return plain("The share of developed shots goes from %1 (known on %2 shots) to %3 (known on %4 shots).")
            .arg(percentOf(c.before), shotsA, percentOf(c.after), shotsB);
    return {};
}

QString rangeLabel(const Filter& f) {
    if (f.yearFrom && f.yearTo) return *f.yearFrom == *f.yearTo ? QString::number(*f.yearFrom) : QStringLiteral("%1-%2").arg(*f.yearFrom).arg(*f.yearTo);
    return {};
}

// The leader of a gear list, or "no data".
QString leaderOf(const std::vector<GearSpan>& gear, bool cameras = false) {
    if (gear.empty()) return plain("no data");
    return (cameras ? cameraLabel(gear.front().label) : QString::fromStdString(gear.front().label)).toHtmlEscaped();
}

// Profiles side by side (two periods, or the contexts): the figures of the page that make sense to put next to each other.
using Column = std::pair<QString, const Profile*>;

QString profileTable(const std::vector<Column>& columns) {
    const auto row = [&columns](const QString& label, const std::function<QString(const Profile&)>& cell) {
        QString html = QStringLiteral("<tr><td>%1</td>").arg(label);
        for (const Column& c : columns) html += QStringLiteral("<td align=right>&nbsp;&nbsp;%1</td>").arg(cell(*c.second));
        return html + QStringLiteral("</tr>");
    };
    const auto mode = [](const Profile& p) {
        return p.exposureProgram.rows.empty() ? plain("no data") : categoryLabel(Dim::ExposureProgram, p.exposureProgram.rows.front().label);
    };
    QString html = QStringLiteral("<table cellspacing=2><tr><td></td>");
    for (const Column& c : columns) html += QStringLiteral("<td align=right><b>&nbsp;&nbsp;%1</b></td>").arg(c.first.toHtmlEscaped());
    html += QStringLiteral("</tr>");
    html += row(plain("Shots"), [](const Profile& p) { return count(p.shots); });
    html += row(plain("Focal length (35 mm equivalent)"), [](const Profile& p) { return statLabel(Measure::MedianFocalLength35, p.focalLength35); });
    html += row(plain("Aperture"), [](const Profile& p) { return statLabel(Measure::MedianAperture, p.aperture); });
    html += row(plain("Shutter speed"), [](const Profile& p) { return statLabel(Measure::MedianShutterSpeed, p.shutterSpeed); });
    html += row(plain("ISO"), [](const Profile& p) { return statLabel(Measure::MedianIso, p.iso); });
    html += row(plain("Most used make"), [](const Profile& p) { return leaderOf(p.makes); });
    html += row(plain("Most used camera"), [](const Profile& p) { return leaderOf(p.cameras, true); });
    html += row(plain("Most used lens"), [](const Profile& p) { return leaderOf(p.lenses); });
    html += row(plain("Most used exposure mode"), mode);
    html += row(plain("Developed"), [](const Profile& p) { return percent(p.developed); });
    html += row(plain("Edited"), [](const Profile& p) { return percent(p.edited); });
    html += row(plain("Rejected"), [](const Profile& p) { return percent(p.rejected); });
    html += row(plain("Average rating"), [](const Profile& p) { return statLabel(Measure::AverageRating, p.rating); });
    return html + QStringLiteral("</table>");
}

}  // namespace

ProfileView::ProfileView(QWidget* parent) : QWidget(parent) {
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    // The two periods to compare: off until asked, so the page stays what it was.
    periods_ = new QGroupBox;
    periods_->setCheckable(true);
    periods_->setChecked(false);
    auto* grid = new QGridLayout(periods_);
    aLabel_ = new QLabel;
    bLabel_ = new QLabel;
    toA_ = new QLabel;
    toB_ = new QLabel;
    aFrom_ = new QComboBox;
    aTo_ = new QComboBox;
    bFrom_ = new QComboBox;
    bTo_ = new QComboBox;
    grid->addWidget(aLabel_, 0, 0);
    grid->addWidget(aFrom_, 0, 1);
    grid->addWidget(toA_, 0, 2);
    grid->addWidget(aTo_, 0, 3);
    grid->addWidget(bLabel_, 1, 0);
    grid->addWidget(bFrom_, 1, 1);
    grid->addWidget(toB_, 1, 2);
    grid->addWidget(bTo_, 1, 3);
    grid->setColumnStretch(4, 1);
    outer->addWidget(periods_);
    connect(periods_, &QGroupBox::toggled, this, [this] { refresh(); });
    for (QComboBox* box : {aFrom_, aTo_, bFrom_, bTo_}) connect(box, &QComboBox::activated, this, [this] { refresh(); });
    // The contexts side by side: off until asked too. It needs contexts in the catalog.
    contexts_ = new QGroupBox;
    contexts_->setCheckable(true);
    contexts_->setChecked(false);
    contextsNote_ = new QLabel;
    contextsNote_->setWordWrap(true);
    contextsNote_->setForegroundRole(QPalette::PlaceholderText);
    auto* contextsLayout = new QVBoxLayout(contexts_);
    contextsLayout->addWidget(contextsNote_);
    outer->addWidget(contexts_);
    connect(contexts_, &QGroupBox::toggled, this, [this] { refresh(); });
    retranslate();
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
    fillYears();   // the catalog may have changed under the same engine (an indexing pass ended): the years are read again
    contexts_->setEnabled(engine_ && engine_->count(Filter{}, Dim::Context).known > 0);
    refresh();
}

// The years the catalog holds, for the four lists. A first start picks the oldest year for A and the latest for B; a
// choice the person made is kept when the catalog still holds that year (the lists are filled again at every refresh).
void ProfileView::fillYears() {
    const std::vector<int> years = engine_ ? engine_->years() : std::vector<int>{};
    const QComboBox* boxes[] = {aFrom_, aTo_, bFrom_, bTo_};
    int kept[4];
    for (int i = 0; i < 4; ++i) kept[i] = boxes[i]->currentData().toInt();
    int i = 0;
    for (QComboBox* box : {aFrom_, aTo_, bFrom_, bTo_}) {
        const bool latest = i >= 2;
        box->clear();
        for (int y : years) box->addItem(QString::number(y), y);
        if (!years.empty()) {
            const int at = box->findData(kept[i]);
            box->setCurrentIndex(at >= 0 ? at : (latest ? static_cast<int>(years.size()) - 1 : 0));
        }
        ++i;
    }
    periods_->setEnabled(!years.empty());
}

// The filter of the panel with the years of one period: the other choices (camera, lens...) apply to both periods.
Filter ProfileView::periodFilter(const QComboBox* from, const QComboBox* to) const {
    Filter f = filter_;
    int a = from->currentData().toInt(), b = to->currentData().toInt();
    if (a > b) std::swap(a, b);   // the order the person picked them in does not matter
    f.yearFrom = a;
    f.yearTo = b;
    return f;
}

void ProfileView::retranslate() {
    periods_->setTitle(tr("Compare two periods"));
    aLabel_->setText(tr("Period A:"));
    bLabel_->setText(tr("Period B:"));
    toA_->setText(tr("to"));
    toB_->setText(tr("to"));
    contexts_->setTitle(tr("Compare the contexts"));
    contextsNote_->setText(tr("The practice of each context next to the others, and what sets each one apart from the rest of the shots. "
                              "Contexts come from the folder files or from the keyword rules (Settings, Contexts)."));
}

void ProfileView::changeEvent(QEvent* event) {
    if (event->type() == QEvent::LanguageChange && contentLayout_) {
        retranslate();
        refresh();
    }
    QWidget::changeEvent(event);
}

// What a widget of the page says, kept for the PDF: the page is built once, from the engine, and shown twice.
void ProfileView::record(QWidget* w) {
    if (auto* c = qobject_cast<BarChart*>(w)) {
        blocks_.append({ReportBlock::Kind::Chart, QString(), c->bars()});
    } else if (auto* l = qobject_cast<QLabel*>(w)) {
        if (l->text().startsWith(QLatin1String("<h3>")))
            blocks_.append({ReportBlock::Kind::Heading, QTextDocumentFragment::fromHtml(l->text()).toPlainText().trimmed(), {}});
        else
            blocks_.append({l->foregroundRole() == QPalette::PlaceholderText ? ReportBlock::Kind::Note : ReportBlock::Kind::Text, l->text(), {}});
    }
}

void ProfileView::refresh() {
    blocks_.clear();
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
    auto add = [this](QWidget* w) {
        record(w);
        contentLayout_->addWidget(w);
    };

    add(text(tr("<b>%1 shots</b> analysed (%2 files; a RAW and its JPEG count as one shot).").arg(count(p.shots), count(p.photos))));
    add(text(tr("This page describes a practice from the metadata. It shows what is there, how often and how concentrated, and "
                "leaves the reading to the photographer: it never says what a person is like."), true));
    if (p.shots == 0) {
        contentLayout_->addStretch(1);
        return;
    }

    // Two periods, when asked: the same profile counted on each, side by side, and what moved between them
    if (periods_->isChecked() && periods_->isEnabled()) {
        const Filter fa = periodFilter(aFrom_, aTo_), fb = periodFilter(bFrom_, bTo_);
        const Profile pa = engine_->profile(fa), pb = engine_->profile(fb);
        add(heading(tr("Two periods")));
        add(text(profileTable({{rangeLabel(fa), &pa}, {rangeLabel(fb), &pb}})));
        QStringList lines;
        for (const ProfileChange& c : compareProfiles(pa, pb)) lines << QStringLiteral("&bull; ") + sentence(c);
        add(text(lines.isEmpty() ? tr("No figure moves enough between the two periods to be stated.") : lines.join(QStringLiteral("<br>"))));
        add(text(tr("A figure is stated only when both periods stand on at least 30 shots: a median that differs, a most used item that changed, "
                    "or a share that moved by five points or more. The other filters of the panel apply to both periods."), true));
    }

    // The contexts side by side, when asked: one profile each, and what sets each apart from the rest
    if (contexts_->isChecked() && contexts_->isEnabled()) {
        const ProfilesByContext r = engine_->profilesByContext(filter_);
        add(heading(tr("Contexts side by side")));
        add(text(tr("Of the %1 files, %2 have a context, %3 have none and %4 have one that could not be read. %5 files match the keywords of more than "
                    "one rule: the first rule decided.")
                     .arg(count(r.all.photos), count(r.withContext), count(r.withoutContext), count(r.unreadableContext), count(r.ambiguous))));
        constexpr std::size_t kColumns = 5;   // a wider table does not fit the page
        std::vector<Column> columns = {{tr("All"), &r.all}};
        for (std::size_t i = 0; i < r.contexts.size() && i < kColumns; ++i) columns.push_back({QString::fromStdString(r.contexts[i].context), &r.contexts[i].profile});
        add(text(profileTable(columns)));
        if (r.contexts.size() > kColumns)
            add(text(tr("The %1 contexts with the fewest shots are not in the table.").arg(count(r.contexts.size() - kColumns)), true));
        QStringList blocks;
        for (const ContextProfile& c : r.contexts) {
            if (c.againstRest.empty()) continue;
            QStringList lines;
            for (const ProfileChange& change : c.againstRest) lines << QStringLiteral("&bull; ") + sentence(change);
            blocks << QStringLiteral("<b>%1</b>, %2<br>%3").arg(QString::fromStdString(c.context).toHtmlEscaped(), tr("compared with the other shots:"), lines.join(QStringLiteral("<br>")));
        }
        add(text(blocks.isEmpty() ? tr("No figure moves enough between a context and the rest of the shots to be stated.") : blocks.join(QStringLiteral("<br><br>"))));
        add(text(tr("A figure is stated only when the context and the rest each stand on at least 30 shots: a median that differs, a most used item "
                    "that changed, or a share that moved by five points or more. The other filters of the panel apply to every column. "
                    "The engine never says what a context is: the names are yours."), true));
    }

    // What the figures say
    if (!p.observations.empty()) {
        add(heading(tr("What the figures say")));
        QStringList lines;
        for (const Observation& o : p.observations) lines << QStringLiteral("&bull; ") + sentence(o);
        add(text(lines.join(QStringLiteral("<br>"))));
        add(text(tr("Each figure says on how many shots it stands. None is stated on fewer than 30 shots."), true));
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

    // Subjects and contexts
    if (p.contexts.known > 0 || p.subjects.known > 0) {
        add(heading(tr("Subjects and contexts")));
        if (p.contexts.known > 0) {
            add(text(tr("Contexts")));
            add(chart(barsOf(p.contexts, Dim::Context)));
            add(text(standsOn(p.contexts), true));
        }
        if (p.subjects.known > 0) {
            add(text(tr("Subjects")));
            add(chart(barsOf(p.subjects, Dim::Subject)));
            add(text(standsOn(p.subjects), true));
        }
    }

    // Equipment
    add(heading(tr("Equipment")));
    if (!p.makes.empty()) {
        add(text(tr("Makes, models confused, with the years they were used in")));
        add(chart(gearBars(p.makes)));
    }
    add(text(tr("Cameras, with the years they were used in")));
    add(chart(gearBars(p.cameras, true)));
    add(text(tr("Lenses, with the years they were used in")));
    add(chart(gearBars(p.lenses)));

    // Development
    add(heading(tr("Development")));
    add(text(tr("Developed: %8 (%9)<br>Edited: %1 (%2)<br>Rejected: %3 (%4)<br>Picked: %5 (%6)<br>Average rating: %7")
                 .arg(percent(p.edited), knownText(p.edited), percent(p.rejected), knownText(p.rejected), percent(p.picked), knownText(p.picked),
                      statLabel(Measure::AverageRating, p.rating), percent(p.developed), knownText(p.developed))));
    contentLayout_->addStretch(1);
}

}  // namespace sillage::app

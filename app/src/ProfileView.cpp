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
#include "sillage/datetime.h"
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

// " , 12 computed*, 3 estimated*" after the shots of a lens or a camera whose focal lengths were not all written by the camera.
QString basisNote(std::size_t computed, std::size_t estimated) {
    QStringList parts;
    if (computed > 0) parts << QCoreApplication::translate("sillage::app::ProfileView", "%1 computed*").arg(count(computed));
    if (estimated > 0) parts << QCoreApplication::translate("sillage::app::ProfileView", "%1 estimated*").arg(count(estimated));
    return parts.isEmpty() ? QString() : QStringLiteral(", ") + parts.join(QStringLiteral(", "));
}

bool anyBasis(const Profile& p) {
    const auto some = [](const std::vector<FocalUsage>& v) { return std::any_of(v.begin(), v.end(), [](const FocalUsage& u) { return u.computed + u.estimated > 0; }); };
    return some(p.focalByLens) || some(p.focalByCamera) ||
           std::any_of(p.focalByMake.begin(), p.focalByMake.end(), [](const FocalPairing& f) { return f.computed + f.estimated > 0; });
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

// What each bar stands on, so that a click can list its files. The counting is the engine's, told again row by row
// (test_profileview checks that every bar finds as many rows as it shows). The lambdas keep the dataset they read.
void keepText(QVector<Bar>& bars, const DatasetPtr& d, DictColumn Dataset::*column, const std::vector<std::string>& labels) {
    for (int i = 0; i < bars.size(); ++i)
        bars[i].keeps = [d, column, label = labels[static_cast<std::size_t>(i)]](std::size_t row) {
            const DictColumn& c = (*d).*column;
            return c.known(row) && c.text(row) == label;
        };
}

std::vector<std::string> labelsOf(const std::vector<CountRow>& rows) {
    std::vector<std::string> out;
    for (const CountRow& r : rows) out.push_back(r.label);
    return out;
}

std::vector<std::string> labelsOf(const std::vector<GearSpan>& gear) {
    std::vector<std::string> out;
    for (const GearSpan& g : gear) out.push_back(g.label);
    return out;
}

// A value on the edge of two buckets is counted in the first one only, here as in the engine.
void keepRanges(QVector<Bar>& bars, const DatasetPtr& d, sillage::Column<double> Dataset::*column, const std::vector<CountRow>& rows) {
    std::vector<Range> before;
    for (int i = 0; i < bars.size(); ++i) {
        const Range range = *rows[static_cast<std::size_t>(i)].range;
        bars[i].keeps = [d, column, range, before](std::size_t row) {
            const sillage::Column<double>& c = (*d).*column;
            if (!c.known(row)) return false;
            const double v = c.value(row);
            const auto holds = [v](const Range& r) { return v >= r.min && v <= r.max; };
            return holds(range) && std::none_of(before.begin(), before.end(), holds);
        };
        before.push_back(range);
    }
}

// The bars of the most used whole millimetres, 35 mm equivalent.
QVector<Bar> millimetreBars(const std::vector<CountRow>& rows, const DatasetPtr& d) {
    QVector<Bar> out;
    for (const CountRow& r : rows) {
        const long long mm = std::llround((r.range->min + r.range->max) / 2);
        out.append({QString::fromStdString(r.label), static_cast<qint64>(r.count), [d, mm](std::size_t row) {
                        return d->focalLength35.known(row) && std::llround(d->focalLength35.value(row)) == mm;
                    }});
    }
    return out;
}

void keepRhythm(QVector<Bar>& bars, const DatasetPtr& d, const Counts& c, Kind kind) {
    for (int i = 0; i < bars.size(); ++i) {
        const std::string& label = c.rows[static_cast<std::size_t>(i)].label;
        // Weekdays and hours come in calendar order with their empty rows, so the place of the bar is its value.
        const int wanted = kind == Kind::Weekday || kind == Kind::Hour ? i : std::stoi(label);
        bars[i].keeps = [d, kind, wanted](std::size_t row) {
            if (!d->takenAt.known(row)) return false;
            const std::int64_t seconds = d->takenAt.value(row);
            const CivilTime t = civilFromLocalSeconds(seconds);
            if (kind == Kind::Month) return t.month == wanted;
            if (kind == Kind::Hour) return t.hour == wanted;
            if (kind == Kind::Plain) return t.year == wanted;
            const std::int64_t day = seconds >= 0 ? seconds / 86400 : -((-seconds + 86399) / 86400);
            return static_cast<int>(((day + 3) % 7 + 7) % 7) == wanted;  // Monday is 0: 1970-01-01 was a Thursday
        };
    }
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
    // After the crop the person made: only when one of the columns has cropped shots, as on the page.
    if (std::any_of(columns.begin(), columns.end(), [](const Column& c) { return c.second->cropped > 0; }))
        html += row(plain("Focal length (35 mm equivalent, after crop)"),
                    [](const Profile& p) { return statLabel(Measure::MedianFocalLength35Effective, p.focalLength35Effective); });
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
    const DatasetPtr d = engine_->dataset();
    auto add = [this](QWidget* w) {
        record(w);
        contentLayout_->addWidget(w);
    };
    // A chart whose bars lead to their files: a click gives the rows of the bar among the shots of the page.
    auto addChart = [this, d, &add](const QString& title, QVector<Bar> bars) {
        BarChart* c = chart(std::move(bars));
        c->setToolTip(tr("Click a bar to list its files."));
        connect(c, &BarChart::clicked, this, [this, c, d, title](int i) {
            const Bar bar = c->bars().at(i);
            Selection rows;
            for (const std::uint32_t row : select(*d, filter_)) {
                const bool twin = d->fileKind.known(row) && (d->fileKind.text(row) == "jpeg_of_pair" || d->fileKind.text(row) == "derived");
                if (!twin && bar.keeps(row)) rows.push_back(row);
            }
            emit filesRequested(QStringLiteral("%1, %2").arg(title, bar.label), rows);
        });
        add(c);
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
    const struct { const char* title; const Counts* counts; Dim dim; Kind kind; } rhythm[] = {
        {QT_TR_NOOP("By year"), &p.byYear, Dim::Year, Kind::Plain}, {QT_TR_NOOP("By month of the year, all years together"), &p.byMonth, Dim::Month, Kind::Month},
        {QT_TR_NOOP("By day of the week"), &p.byWeekday, Dim::Year, Kind::Weekday}, {QT_TR_NOOP("By hour of the day"), &p.byHour, Dim::Year, Kind::Hour}};
    for (const auto& h : rhythm) {
        add(text(tr(h.title)));
        QVector<Bar> bars = barsOf(*h.counts, h.dim, h.kind);
        keepRhythm(bars, d, *h.counts, h.kind);
        addChart(tr(h.title), bars);
    }
    add(text(tr("Counted on the %1 shots with a known date.").arg(count(p.byYear.known)), true));

    // Technique
    add(heading(tr("Technique")));
    add(text(tr("Focal length: %1 (median), %2 in 35 mm equivalent%7<br>Aperture: %3<br>Shutter speed: %4<br>ISO: %5<br>Exposure compensation: %6")
                 .arg(statLabel(Measure::MedianFocalLength, p.focalLength), statLabel(Measure::MedianFocalLength35, p.focalLength35),
                      statLabel(Measure::MedianAperture, p.aperture), statLabel(Measure::MedianShutterSpeed, p.shutterSpeed),
                      statLabel(Measure::MedianIso, p.iso), statLabel(Measure::MedianExposureCompensation, p.exposureCompensation),
                      p.focalComputed + p.focalEstimated > 0 ? QStringLiteral("*") : QString())));
    // The crop the person made in a development program (ART, RawTherapee, darktable, DxO, Lightcraft): shown only where a sidecar says so.
    if (p.cropped > 0)
        add(text(tr("Crops: %1 of the %2 shots with a known crop were cropped in a development program. Once the crop is counted, the focal length is %3 (median), "
                    "%4 in 35 mm equivalent. A shot with no known crop keeps its real focal length.")
                     .arg(count(p.cropped), count(p.cropKnown), statLabel(Measure::MedianFocalLengthEffective, p.focalLengthEffective),
                          statLabel(Measure::MedianFocalLength35Effective, p.focalLength35Effective))));
    if (p.topFocalShare.value)
        add(text(tr("%1 of the shots with a known focal length were made at the three most used focal lengths; %2 focal lengths hold at least 2% of the shots each. "
                    "A high share is a habit, a low one a wide use of the range: neither is better.")
                     .arg(percent(p.topFocalShare), count(p.focalLengthsUsed))));
    if (!p.topFocalLengths35.empty()) {
        add(text(tr("Most used focal lengths (35 mm equivalent)")));
        addChart(tr("Most used focal lengths (35 mm equivalent)"), millimetreBars(p.topFocalLengths35, d));
    }
    const auto addRanges = [&](const QString& title, const Counts& counts, sillage::Column<double> Dataset::*column) {
        QVector<Bar> bars = barsOf(counts, Dim::Year);
        keepRanges(bars, d, column, counts.rows);
        addChart(title, bars);
    };
    const struct { const char* title; const Counts* counts; sillage::Column<double> Dataset::*column; } hist[] = {
        {QT_TR_NOOP("Focal length (real, by range)"), &p.focalLengths, &Dataset::focalLength}, {QT_TR_NOOP("Aperture"), &p.apertures, &Dataset::aperture},
        {QT_TR_NOOP("Shutter speed"), &p.shutterSpeeds, &Dataset::shutterSpeedS}, {QT_TR_NOOP("ISO"), &p.isos, &Dataset::iso},
        {QT_TR_NOOP("Exposure compensation"), &p.compensations, &Dataset::exposureCompensation}};
    for (const auto& h : hist) {
        add(text(tr(h.title)));
        addRanges(tr(h.title), *h.counts, h.column);
        add(text(standsOn(*h.counts), true));
        if (h.counts == &p.focalLengths && p.cropped > 0) {
            add(text(tr("Focal length (real, after the crop, by range)")));
            addRanges(tr("Focal length (real, after the crop, by range)"), p.focalLengthsEffective, &Dataset::focalEffective);
            add(text(standsOn(p.focalLengthsEffective), true));
        }
    }

    // Habits
    add(heading(tr("Habits")));
    const struct { const char* title; const Counts* counts; Dim dim; DictColumn Dataset::*column; } habits[] = {
        {QT_TR_NOOP("Exposure mode"), &p.exposureProgram, Dim::ExposureProgram, &Dataset::exposureProgram},
        {QT_TR_NOOP("Prime or zoom"), &p.lensKind, Dim::LensKind, &Dataset::lensKind},
        {QT_TR_NOOP("Files of the shot"), &p.fileKind, Dim::FileKind, &Dataset::fileKind},
        {QT_TR_NOOP("Picture style"), &p.pictureStyle, Dim::PictureStyle, &Dataset::pictureStyle}};
    for (const auto& h : habits) {
        add(text(tr(h.title)));
        QVector<Bar> bars = barsOf(*h.counts, h.dim);
        keepText(bars, d, h.column, labelsOf(h.counts->rows));
        addChart(tr(h.title), bars);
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
            QVector<Bar> bars = barsOf(p.contexts, Dim::Context);
            keepText(bars, d, &Dataset::context, labelsOf(p.contexts.rows));
            addChart(tr("Contexts"), bars);
            add(text(standsOn(p.contexts), true));
        }
        if (p.subjects.known > 0) {
            add(text(tr("Subjects")));
            QVector<Bar> bars = barsOf(p.subjects, Dim::Subject);
            keepText(bars, d, &Dataset::subject, labelsOf(p.subjects.rows));
            addChart(tr("Subjects"), bars);
            add(text(standsOn(p.subjects), true));
        }
    }

    // Equipment
    add(heading(tr("Equipment")));
    if (!p.makes.empty()) {
        add(text(tr("Makes, models confused, with the years they were used in")));
        QVector<Bar> bars = gearBars(p.makes);
        keepText(bars, d, &Dataset::make, labelsOf(p.makes));
        addChart(tr("Makes"), bars);
    }
    add(text(tr("Cameras, with the years they were used in")));
    QVector<Bar> cameraBars = gearBars(p.cameras, true);
    keepText(cameraBars, d, &Dataset::camera, labelsOf(p.cameras));
    addChart(tr("Cameras"), cameraBars);
    add(text(tr("Lenses, with the years they were used in")));
    QVector<Bar> lensBars = gearBars(p.lenses);
    keepText(lensBars, d, &Dataset::lens, labelsOf(p.lenses));
    addChart(tr("Lenses"), lensBars);

    // Focal lengths really used, per lens and per camera
    if (!p.focalByLens.empty() || !p.focalByCamera.empty()) {
        add(heading(tr("Focal lengths really used")));
        add(text(tr("35 mm equivalent, counted on the shots of each lens or camera that have a focal length."), true));
        const auto usage = [&](const QString& title, const std::vector<FocalUsage>& list, bool cameras) {
            if (list.empty()) return;
            add(text(title));
            for (const FocalUsage& u : list) {
                const QString name = cameras ? cameraLabel(u.label) : QString::fromStdString(u.label);
                if (!u.median) {
                    add(text(tr("<b>%1</b> (%2 shots): no focal length recorded").arg(name.toHtmlEscaped(), count(u.shots))));
                    continue;
                }
                QStringList tops;
                for (const CountRow& r : u.top) tops << QStringLiteral("%1 (%2)").arg(QString::fromStdString(r.label), count(r.count));
                add(text(tr("<b>%1</b> (%2 shots, %3 with a focal length%8)<br>From %4 to %5, median %6<br>Most used: %7")
                             .arg(name.toHtmlEscaped(), count(u.shots), count(u.known), formatMeasure(Measure::MedianFocalLength35, *u.lowest),
                                  formatMeasure(Measure::MedianFocalLength35, *u.highest), formatMeasure(Measure::MedianFocalLength35, *u.median), tops.join(QStringLiteral(", ")),
                                  basisNote(u.computed, u.estimated))));
                // The bars of one lens or camera: its shots only, with a focal length above zero.
                QVector<Bar> bars = barsOf(u.ranges, Dim::Year);
                keepRanges(bars, d, &Dataset::focalLength35, u.ranges.rows);
                const DictColumn Dataset::*gear = cameras ? &Dataset::camera : &Dataset::lens;
                for (Bar& bar : bars)
                    bar.keeps = [d, gear, label = u.label, inRange = bar.keeps](std::size_t row) {
                        const DictColumn& c = (*d).*gear;
                        return c.known(row) && c.text(row) == label && inRange(row) && d->focalLength35.value(row) > 0;
                    };
                addChart(name, bars);
            }
        };
        usage(tr("By lens"), p.focalByLens, false);
        usage(tr("By camera"), p.focalByCamera, true);

        // Make by make: which focal lengths each camera is used at with each lens, to see where a body feels at home.
        if (!p.focalByMake.empty()) {
            add(text(tr("Make by make: the focal lengths used with each lens on each camera")));
            for (std::size_t i = 0; i < p.focalByMake.size();) {
                const std::string& make = p.focalByMake[i].make;
                QString html = QStringLiteral("<b>%1</b><table cellspacing=2><tr><td><i>%2</i></td><td><i>%3</i></td><td align=right><i>&nbsp;&nbsp;%4</i></td>"
                                              "<td align=right><i>&nbsp;&nbsp;%5</i></td><td align=right><i>&nbsp;&nbsp;%6</i></td><td><i>&nbsp;&nbsp;%7</i></td></tr>")
                                   .arg(make.empty() ? tr("Unknown make").toHtmlEscaped() : QString::fromStdString(make).toHtmlEscaped(), tr("Camera"), tr("Lens"),
                                        tr("Shots"), tr("Range"), tr("Median"), tr("Most used"));
                std::string camera;
                for (; i < p.focalByMake.size() && p.focalByMake[i].make == make; ++i) {
                    const FocalPairing& f = p.focalByMake[i];
                    QStringList tops;
                    for (const CountRow& r : f.top) tops << QStringLiteral("%1 (%2)").arg(QString::fromStdString(r.label), count(r.count));
                    const QString range = f.median ? tr("%1 to %2").arg(formatMeasure(Measure::MedianFocalLength35, *f.lowest), formatMeasure(Measure::MedianFocalLength35, *f.highest)) : tr("no data");
                    const QString star = f.computed + f.estimated > 0 ? QStringLiteral("*") : QString();
                    html += QStringLiteral("<tr><td>%1</td><td>%2</td><td align=right>&nbsp;&nbsp;%3</td><td align=right>&nbsp;&nbsp;%4</td><td align=right>&nbsp;&nbsp;%5</td><td>&nbsp;&nbsp;%6</td></tr>")
                                .arg(f.camera == camera ? QString() : QString::fromStdString(f.camera).toHtmlEscaped(), QString::fromStdString(f.lens).toHtmlEscaped(),
                                     count(f.shots), range + star, f.median ? formatMeasure(Measure::MedianFocalLength35, *f.median) + star : QString(), tops.join(QStringLiteral(", ")));
                    camera = f.camera;
                }
                add(text(html + QStringLiteral("</table>")));
            }
            add(text(tr("35 mm equivalent. Shots without a camera or a lens are left out; only the most used pairings of each make are listed."), true));
        }
    }

    // Development
    add(heading(tr("Development")));
    add(text(tr("Developed: %8 (%9)<br>Edited: %1 (%2)<br>Rejected: %3 (%4)<br>Picked: %5 (%6)<br>Average rating: %7")
                 .arg(percent(p.edited), knownText(p.edited), percent(p.rejected), knownText(p.rejected), percent(p.picked), knownText(p.picked),
                      statLabel(Measure::AverageRating, p.rating), percent(p.developed), knownText(p.developed))));
    // The asterisk of the focal lengths, explained once, at the foot of the page, when it appears anywhere.
    if (p.focalComputed + p.focalEstimated > 0 || anyBasis(p)) {
        add(text(tr("* Focal length not written by the camera as such: computed by ExifTool from the focal length and the crop factor of the sensor, "
                    "or estimated by Sillage (from the focal length a manual lens declares, or from the crop factor seen on the other photos of the same "
                    "camera). %1 of the %2 shots with a 35 mm equivalent are concerned: %3 computed, %4 estimated. See the Help, Profile, "
                    "\"Computed and estimated focal lengths\".")
                     .arg(count(p.focalComputed + p.focalEstimated), count(p.focalLength35.known), count(p.focalComputed), count(p.focalEstimated)), true));
    }
    contentLayout_->addStretch(1);
}

}  // namespace sillage::app

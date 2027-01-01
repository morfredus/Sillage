// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "Labels.h"

#include <map>

#include <cmath>

#include <QCoreApplication>
#include <QLocale>

namespace sillage::app {

namespace {

constexpr Choice kNumericBase = 1000;

struct DimName {
    Dim dim;
    const char* name;
};
const DimName kDims[] = {
    {Dim::Make, QT_TRANSLATE_NOOP("Labels", "Make")},
    {Dim::Camera, QT_TRANSLATE_NOOP("Labels", "Camera")},
    {Dim::Lens, QT_TRANSLATE_NOOP("Labels", "Lens")},
    {Dim::FileType, QT_TRANSLATE_NOOP("Labels", "File type")},
    {Dim::Folder, QT_TRANSLATE_NOOP("Labels", "Folder")},
    {Dim::Context, QT_TRANSLATE_NOOP("Labels", "Context")},
    {Dim::Subject, QT_TRANSLATE_NOOP("Labels", "Subject")},
    {Dim::Year, QT_TRANSLATE_NOOP("Labels", "Year")},
    {Dim::Month, QT_TRANSLATE_NOOP("Labels", "Month")},
    {Dim::Rating, QT_TRANSLATE_NOOP("Labels", "Rating")},
    {Dim::Rejected, QT_TRANSLATE_NOOP("Labels", "Rejected")},
    {Dim::Picked, QT_TRANSLATE_NOOP("Labels", "Picked")},
    {Dim::Edited, QT_TRANSLATE_NOOP("Labels", "Edited")},
    {Dim::Developed, QT_TRANSLATE_NOOP("Labels", "Developed")},
    {Dim::Source, QT_TRANSLATE_NOOP("Labels", "Metadata source")},
    {Dim::ColorLabel, QT_TRANSLATE_NOOP("Labels", "Color label")},
    {Dim::Keyword, QT_TRANSLATE_NOOP("Labels", "Keyword")},
    {Dim::DevelopedIn, QT_TRANSLATE_NOOP("Labels", "Developed in")},
    {Dim::EditedIn, QT_TRANSLATE_NOOP("Labels", "Edited in")},
    {Dim::ExposureProgram, QT_TRANSLATE_NOOP("Labels", "Exposure mode")},
    {Dim::PictureStyle, QT_TRANSLATE_NOOP("Labels", "Picture style")},
    {Dim::FileKind, QT_TRANSLATE_NOOP("Labels", "Files of the shot")},
    {Dim::LensKind, QT_TRANSLATE_NOOP("Labels", "Lens kind")},
    {Dim::Unreadable, QT_TRANSLATE_NOOP("Labels", "Unreadable file")},
};

struct NumName {
    NumDim num;
    const char* name;
};
const NumName kNums[] = {
    {NumDim::FocalLength, QT_TRANSLATE_NOOP("Labels", "Focal length")},
    {NumDim::FocalLength35, QT_TRANSLATE_NOOP("Labels", "35 mm equivalent")},
    {NumDim::FocalLengthEffective, QT_TRANSLATE_NOOP("Labels", "Focal length (after crop)")},
    {NumDim::Aperture, QT_TRANSLATE_NOOP("Labels", "Aperture")},
    {NumDim::Iso, QT_TRANSLATE_NOOP("Labels", "ISO")},
    {NumDim::ShutterSpeed, QT_TRANSLATE_NOOP("Labels", "Shutter speed")},
    {NumDim::ExposureCompensation, QT_TRANSLATE_NOOP("Labels", "Exposure compensation")},
};

struct MeasureName {
    Measure measure;
    const char* name;
};
const MeasureName kMeasures[] = {
    {Measure::Count, QT_TRANSLATE_NOOP("Labels", "Number of photos")},
    {Measure::MedianFocalLength, QT_TRANSLATE_NOOP("Labels", "Median focal length")},
    {Measure::MedianAperture, QT_TRANSLATE_NOOP("Labels", "Median aperture")},
    {Measure::MedianIso, QT_TRANSLATE_NOOP("Labels", "Median ISO")},
    {Measure::MedianShutterSpeed, QT_TRANSLATE_NOOP("Labels", "Median shutter speed")},
    {Measure::MedianFocalLength35, QT_TRANSLATE_NOOP("Labels", "Median focal length (35 mm equivalent)")},
    {Measure::MedianFocalLengthEffective, QT_TRANSLATE_NOOP("Labels", "Median focal length (cropped)")},
    {Measure::MedianFocalLength35Effective, QT_TRANSLATE_NOOP("Labels", "Median 35 mm equivalent (cropped)")},
    {Measure::MedianExposureCompensation, QT_TRANSLATE_NOOP("Labels", "Median exposure compensation")},
    {Measure::AverageRating, QT_TRANSLATE_NOOP("Labels", "Average rating")},
    {Measure::EditedRate, QT_TRANSLATE_NOOP("Labels", "Share edited")},
    {Measure::DevelopedRate, QT_TRANSLATE_NOOP("Labels", "Share developed")},
    {Measure::RejectedRate, QT_TRANSLATE_NOOP("Labels", "Share rejected")},
    {Measure::PickedRate, QT_TRANSLATE_NOOP("Labels", "Share picked")},
    {Measure::KeywordRate, QT_TRANSLATE_NOOP("Labels", "Share with keywords")},
};

QString tr(const char* text) { return QCoreApplication::translate("Labels", text); }

struct Named {
    const char* key;
    const char* name;
};
const Named kFields[] = {
    {"taken_at", QT_TRANSLATE_NOOP("Labels", "Capture date")},
    {"camera", QT_TRANSLATE_NOOP("Labels", "Camera")},
    {"lens", QT_TRANSLATE_NOOP("Labels", "Lens")},
    {"focal_length", QT_TRANSLATE_NOOP("Labels", "Focal length")},
    {"aperture", QT_TRANSLATE_NOOP("Labels", "Aperture")},
    {"iso", QT_TRANSLATE_NOOP("Labels", "ISO")},
    {"shutter_speed_s", QT_TRANSLATE_NOOP("Labels", "Shutter speed")},
    {"latitude", QT_TRANSLATE_NOOP("Labels", "Latitude")},
    {"longitude", QT_TRANSLATE_NOOP("Labels", "Longitude")},
    {"rating", QT_TRANSLATE_NOOP("Labels", "Rating")},
    {"rejected", QT_TRANSLATE_NOOP("Labels", "Rejected")},
    {"edited_any", QT_TRANSLATE_NOOP("Labels", "Edited")},
    {"picked", QT_TRANSLATE_NOOP("Labels", "Picked")},
    {"developed", QT_TRANSLATE_NOOP("Labels", "Developed")},
    {"keywords", QT_TRANSLATE_NOOP("Labels", "Keywords")},
    {"color_labels", QT_TRANSLATE_NOOP("Labels", "Color labels")},
    {"source", QT_TRANSLATE_NOOP("Labels", "Metadata source")},
};
const Named kGroups[] = {
    {"shooting", QT_TRANSLATE_NOOP("Labels", "Shooting")},
    {"place", QT_TRANSLATE_NOOP("Labels", "Place")},
    {"development", QT_TRANSLATE_NOOP("Labels", "Development")},
};

QString noData() { return tr("no data"); }

QString statText(Measure measure, const Stat& stat) { return stat.value ? formatMeasure(measure, *stat.value) : noData(); }

// "35 mm (120), 50 mm (80)": the values most often met, each with its photos.
QString topText(const std::vector<CountRow>& rows) {
    if (rows.empty()) return noData();
    QStringList parts;
    const QLocale locale;
    for (const CountRow& r : rows)
        parts << QStringLiteral("%1 (%2)").arg(QString::fromStdString(r.label), locale.toString(static_cast<qulonglong>(r.count)));
    return parts.join(QStringLiteral(", "));
}

}  // namespace

Choice choiceOf(Dim dim) { return static_cast<Choice>(dim); }
Choice choiceOf(NumDim num) { return kNumericBase + static_cast<Choice>(num); }
bool isNumeric(Choice choice) { return choice >= kNumericBase; }
bool isFocal(Choice choice) {
    if (!isNumeric(choice)) return false;
    const NumDim n = axisOf(choice).num;
    return n == NumDim::FocalLength || n == NumDim::FocalLength35 || n == NumDim::FocalLengthEffective;
}
Dim dimOf(Choice choice) { return static_cast<Dim>(choice); }

Axis axisOf(Choice choice) {
    return isNumeric(choice) ? Axis::buckets(static_cast<NumDim>(choice - kNumericBase)) : Axis::category(dimOf(choice));
}

QString choiceName(Choice choice) {
    if (isNumeric(choice)) {
        for (const NumName& n : kNums)
            if (choiceOf(n.num) == choice) return tr(n.name);
        return {};
    }
    return dimName(dimOf(choice));
}

QVector<Choice> countChoices() {
    QVector<Choice> out;
    for (Dim d : {Dim::Camera, Dim::Make, Dim::Lens, Dim::FileType, Dim::Year, Dim::Month, Dim::Rating, Dim::Rejected, Dim::Picked,
                  Dim::Edited, Dim::Developed, Dim::EditedIn, Dim::DevelopedIn, Dim::Context, Dim::Subject, Dim::Source, Dim::ColorLabel, Dim::Keyword,
                  Dim::ExposureProgram, Dim::PictureStyle, Dim::FileKind, Dim::LensKind})
        out.append(choiceOf(d));
    for (const NumName& n : kNums) out.append(choiceOf(n.num));
    return out;
}

QVector<Choice> axisChoices() {
    QVector<Choice> out;
    for (Choice c : countChoices())
        if (c != choiceOf(Dim::Keyword) && c != choiceOf(Dim::ColorLabel) && c != choiceOf(Dim::DevelopedIn) && c != choiceOf(Dim::EditedIn)) out.append(c);
    return out;
}

QVector<Dim> filterDims() {
    // By theme: the camera, the lens, the shot, the files, the subject, the judgement of the photographer, the work done.
    // The make is not here: the Camera filter holds it (the cameras under their make).
    return {Dim::Camera,
            Dim::Lens, Dim::LensKind,
            Dim::ExposureProgram, Dim::PictureStyle,
            Dim::FileType, Dim::FileKind,
            Dim::Context, Dim::Subject,
            Dim::Rating, Dim::Rejected, Dim::Picked, Dim::ColorLabel,
            Dim::Edited, Dim::EditedIn, Dim::Developed, Dim::DevelopedIn, Dim::Source,
            Dim::Unreadable};
}

QString dimName(Dim dim) {
    for (const DimName& d : kDims)
        if (d.dim == dim) return tr(d.name);
    return {};
}

QString measureName(Measure measure) {
    for (const MeasureName& m : kMeasures)
        if (m.measure == measure) return tr(m.name);
    return {};
}

QVector<Measure> measures() {
    QVector<Measure> out;
    for (const MeasureName& m : kMeasures) out.append(m.measure);
    return out;
}

QString fieldName(const std::string& field) {
    for (const Named& f : kFields)
        if (field == f.key) return tr(f.name);
    return QString::fromStdString(field);
}

QString groupName(const std::string& group) {
    for (const Named& g : kGroups)
        if (group == g.key) return tr(g.name);
    return QString::fromStdString(group);
}

QStringList summaryLabels() {
    QStringList out;
    for (Measure m : {Measure::Count, Measure::MedianFocalLength, Measure::MedianAperture, Measure::MedianIso,
                      Measure::MedianShutterSpeed, Measure::AverageRating, Measure::EditedRate, Measure::RejectedRate,
                      Measure::PickedRate, Measure::KeywordRate})
        out << measureName(m);  // the ten measures of the summary, in the order of summaryValues
    out << tr("Most used focal lengths") << tr("Most used lenses") << tr("Most used keywords") << tr("Metadata sources") << tr("Color labels");
    return out;
}

QStringList summaryValues(const Summary& s) {
    return {formatMeasure(Measure::Count, static_cast<double>(s.photos)),
            statText(Measure::MedianFocalLength, s.focalLength),
            statText(Measure::MedianAperture, s.aperture),
            statText(Measure::MedianIso, s.iso),
            statText(Measure::MedianShutterSpeed, s.shutterSpeed),
            statText(Measure::AverageRating, s.rating),
            statText(Measure::EditedRate, s.edited),
            statText(Measure::RejectedRate, s.rejected),
            statText(Measure::PickedRate, s.picked),
            statText(Measure::KeywordRate, s.keyword),
            topText(s.topFocalLengths),
            topText(s.topLenses),
            topText(s.topKeywords),
            topText(s.topSources),
            topText(s.topColorLabels)};
}

QString statLabel(Measure measure, const Stat& stat) { return statText(measure, stat); }

QString knownText(const Stat& stat) {
    const QLocale locale;
    return tr("known on %1 of %2 photos").arg(locale.toString(static_cast<qulonglong>(stat.known)), locale.toString(static_cast<qulonglong>(stat.total)));
}

// The words for the neutral keys of the engine (exposure mode, files of the shot, lens kind, weekday). An unknown key
// is shown as the engine sent it, so a newer engine never leaves a blank.
QString keyLabel(const std::string& key) {
    static const struct { const char* key; const char* text; } kKeys[] = {
        {"manual", QT_TRANSLATE_NOOP("Labels", "Manual")},
        {"program", QT_TRANSLATE_NOOP("Labels", "Program")},
        {"aperture_priority", QT_TRANSLATE_NOOP("Labels", "Aperture priority")},
        {"shutter_priority", QT_TRANSLATE_NOOP("Labels", "Shutter priority")},
        {"creative", QT_TRANSLATE_NOOP("Labels", "Creative")},
        {"action", QT_TRANSLATE_NOOP("Labels", "Action")},
        {"portrait", QT_TRANSLATE_NOOP("Labels", "Portrait")},
        {"landscape", QT_TRANSLATE_NOOP("Labels", "Landscape")},
        {"raw", QT_TRANSLATE_NOOP("Labels", "RAW only")},
        {"jpeg", QT_TRANSLATE_NOOP("Labels", "JPEG only")},
        {"raw+jpeg", QT_TRANSLATE_NOOP("Labels", "RAW + JPEG")},
        {"jpeg_of_pair", QT_TRANSLATE_NOOP("Labels", "JPEG twin of a RAW")},
        {"derived", QT_TRANSLATE_NOOP("Labels", "Copy saved by an editor")},
        {"prime", QT_TRANSLATE_NOOP("Labels", "Prime lens")},
        {"zoom", QT_TRANSLATE_NOOP("Labels", "Zoom lens")},
    };
    for (const auto& k : kKeys)
        if (key == k.key) return tr(k.text);
    return QString::fromStdString(key);
}

namespace {
std::map<std::string, std::string> gCameraMake;  // model -> make, of the catalog now open
}

void setCameraMakes(const Dataset& d) {
    gCameraMake.clear();
    for (std::size_t i = 0; i < d.rows(); ++i)
        if (d.camera.known(i) && d.make.known(i)) gCameraMake.emplace(d.camera.text(i), d.make.text(i));
}

QString cameraLabel(const std::string& model) {
    const QString text = QString::fromStdString(model);
    const auto it = gCameraMake.find(model);
    if (it == gCameraMake.end()) return text;
    const QString make = QString::fromStdString(it->second);
    return text.startsWith(make, Qt::CaseInsensitive) ? text : make + QLatin1Char(' ') + text;
}

QString categoryLabel(Dim dim, const std::string& key) {
    const QString text = QString::fromStdString(key);
    if (dim == Dim::Camera) return cameraLabel(key);
    if (dim == Dim::Month) return QLocale().monthName(text.toInt(), QLocale::ShortFormat);
    if (dim == Dim::Rejected || dim == Dim::Picked || dim == Dim::Edited || dim == Dim::Developed || dim == Dim::Unreadable) {
        if (key == "true") return tr("Yes");
        if (key == "false") return tr("No");
    }
    if (dim == Dim::DevelopedIn || dim == Dim::EditedIn) {
        if (key == "none") return tr("None");
        if (key == "dxo") return QStringLiteral("DxO PhotoLab");
        if (key == "art") return QStringLiteral("ART");
        if (key == "rawtherapee") return QStringLiteral("RawTherapee");
        if (key == "digikam") return QStringLiteral("digiKam");
        if (key == "lightroom") return QStringLiteral("Lightroom Classic");
        if (key == "lightcraft") return QStringLiteral("Lightcraft");
        return text;
    }
    if (dim == Dim::ExposureProgram || dim == Dim::FileKind || dim == Dim::LensKind) return keyLabel(key);
    return text;
}

QString filterText(const Filter& filter) {
    QStringList parts;
    for (const auto& entry : filter.categories) {
        QStringList values;
        for (const std::string& key : entry.second) values << categoryLabel(entry.first, key);
        if (!values.isEmpty()) parts << QStringLiteral("%1: %2").arg(dimName(entry.first), values.join(QStringLiteral(", ")));
    }
    for (const auto& entry : filter.ranges) {
        if ((entry.first != NumDim::FocalLength && entry.first != NumDim::FocalLength35) || entry.second.empty()) continue;
        const Range& r = entry.second.front();  // the panel writes one, half a millimetre wider than what the person typed
        const QString from = QString::number(r.min > 0 ? qRound(r.min + 0.5) : 0);
        const QString to = r.max < kFocalNoLimit ? QString::number(qRound(r.max - 0.5)) : QString();
        parts << QStringLiteral("%1: %2-%3 mm").arg(choiceName(choiceOf(entry.first)), from, to);
    }
    if (filter.yearFrom || filter.yearTo) {
        const QString from = filter.yearFrom ? QString::number(*filter.yearFrom) : QString();
        const QString to = filter.yearTo ? QString::number(*filter.yearTo) : QString();
        parts << QCoreApplication::translate("Labels", "Years: %1").arg(from == to ? from : from + QStringLiteral("-") + to);
    }
    return parts.join(QStringLiteral("; "));
}

QString formatMeasure(Measure measure, double value) {
    const QLocale locale;
    switch (measure) {
        case Measure::Count:
            return locale.toString(static_cast<qlonglong>(std::llround(value)));
        case Measure::MedianFocalLength:
            return tr("%1 mm").arg(locale.toString(value, 'g', 4));
        case Measure::MedianFocalLength35:
        case Measure::MedianFocalLengthEffective:
        case Measure::MedianFocalLength35Effective:
            return tr("%1 mm").arg(locale.toString(value, 'g', 4));
        case Measure::MedianExposureCompensation:
            return tr("%1 EV").arg(locale.toString(value, 'f', 1));
        case Measure::MedianAperture:
            return tr("f/%1").arg(locale.toString(value, 'g', 3));
        case Measure::MedianIso:
            return locale.toString(value, 'f', 0);
        case Measure::MedianShutterSpeed:
            if (value >= 1) return tr("%1 s").arg(locale.toString(value, 'g', 3));
            return tr("1/%1 s").arg(locale.toString(static_cast<qlonglong>(std::llround(1.0 / value))));
        case Measure::AverageRating:
            return locale.toString(value, 'f', 1);
        case Measure::EditedRate:
        case Measure::DevelopedRate:
        case Measure::RejectedRate:
        case Measure::PickedRate:
        case Measure::KeywordRate:
            return locale.toString(value * 100, 'f', 0) + locale.percent();
    }
    return {};
}

}  // namespace sillage::app

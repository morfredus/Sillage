// Qt side: morfPhoto's ORIGINAL mapTags and readEmbedded on exiftool output (one "[ {...} ]" per line).
#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>
#include "morfphoto/ExifExtractor.h"
#include "morfphoto/LibraryMetadata.h"
using namespace morfphoto;
static QJsonValue opt(const QVariant& v) {
    if (v.isNull()) return QJsonValue(QJsonValue::Null);
    if (v.typeId() == QMetaType::Int) return v.toInt();
    if (v.typeId() == QMetaType::Double) return v.toDouble();
    if (v.typeId() == QMetaType::Bool) return v.toBool();
    return v.toString();
}
template <class T> static QJsonValue o2(const std::optional<T>&) { return QJsonValue(); }
int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QFile in(QString::fromLocal8Bit(argv[1])); in.open(QIODevice::ReadOnly);
    QTextStream out(stdout); out.setEncoding(QStringConverter::Utf8);
    while (!in.atEnd()) {
        const QByteArray line = in.readLine().trimmed(); if (line.isEmpty()) continue;
        QString err; const ExifData d = ExifExtractor::mapTags(QString::fromUtf8(line), &err);
        QJsonObject o; o["src"] = QJsonDocument::fromJson(line).array().first().toObject().value("SourceFile");
        o["ok"] = d.ok;
        if (!d.ok) { o["error"] = err; out << QJsonDocument(o).toJson(QJsonDocument::Compact) << "\n"; continue; }
        o["takenAt"] = opt(d.takenAt); o["make"] = opt(d.make); o["model"] = opt(d.cameraModel); o["lens"] = opt(d.lens);
        o["focal"] = opt(d.focalLength); o["focal35"] = opt(d.focalLength35mm); o["aperture"] = opt(d.aperture);
        o["shutterText"] = opt(d.shutterSpeed); o["shutterS"] = opt(d.shutterSpeedS); o["iso"] = opt(d.iso);
        o["expComp"] = opt(d.exposureCompensation); o["rating"] = opt(d.rating); o["lat"] = opt(d.latitude); o["lon"] = opt(d.longitude);
        const ProviderRead e = readEmbedded(d.raw);
        QJsonObject em; em["source"] = e.source; em["rating"] = opt(e.rating); em["rejected"] = opt(e.rejected);
        em["hasLabels"] = e.hasLabels; em["labels"] = e.labels; em["hasKeywords"] = e.hasKeywords;
        QJsonArray kw; for (const QString& k : e.keywords) kw.append(k); em["keywords"] = kw;
        em["title"] = opt(e.title); em["description"] = opt(e.description); em["creator"] = opt(e.creator); em["rights"] = opt(e.rights);
        o["embedded"] = em;
        out << QJsonDocument(o).toJson(QJsonDocument::Compact) << "\n";
    }
}

// Differential harness, Qt side: runs morfPhoto's ORIGINAL LibraryMetadata code on a folder tree.
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>
#include <algorithm>
#include "morfphoto/LibraryMetadata.h"
using namespace morfphoto;

static const QSet<QString> kImageExt = {"jpg","jpeg","png","tif","tiff","arw","cr2","cr3","nef","orf","rw2","raf","dng","heic","heif","webp","gif","bmp","pef","srw"};

static QJsonValue opt(const QVariant& v) {
    if (v.isNull()) return QJsonValue(QJsonValue::Null);
    if (v.typeId() == QMetaType::Bool) return v.toBool();
    if (v.typeId() == QMetaType::Int) return v.toInt();
    if (v.typeId() == QMetaType::Double) return v.toDouble();
    return v.toString();
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const QString root = QString::fromLocal8Bit(argv[1]);
    const QStringList providers = knownProviders();
    QStringList dirs{root};
    QDirIterator it(root, QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) dirs << it.next();
    std::sort(dirs.begin(), dirs.end());
    QTextStream out(stdout);
    out.setEncoding(QStringConverter::Utf8);
    for (const QString& dir : dirs) {
        QVector<SidecarFile> sidecars;
        QStringList images;
        for (const QFileInfo& fi : QDir(dir).entryInfoList(QDir::Files, QDir::Name)) {
            const QString n = fi.fileName();
            if (n.endsWith(".xmp", Qt::CaseInsensitive) || n.endsWith(".dop", Qt::CaseInsensitive))
                sidecars.push_back({dir, n, fi.size(), 0});
            else if (kImageExt.contains(fi.suffix().toLower())) images << n;
        }
        QSet<QString> lower;
        for (const QString& i : images) lower.insert(i.toLower());
        for (const QString& image : images) {
            const QVector<SidecarRef> refs = matchSidecars(image, dir, sidecars, lower);
            if (refs.isEmpty()) continue;
            // Same steps as Indexer::readLibraryFile.
            QVector<ProviderRead> reads; QVector<SidecarEntry> entries;
            for (const SidecarRef& ref : refs) {
                QFile f(ref.path); QByteArray bytes; const bool opened = f.open(QIODevice::ReadOnly);
                if (opened) bytes = f.read(16 * 1024 * 1024 + 1);
                const bool isDop = ref.name.endsWith(".dop", Qt::CaseInsensitive);
                const bool sizeOk = opened && bytes.size() <= 16 * 1024 * 1024;
                XmpDocument xdoc; if (!isDop && sizeOk) xdoc = parseXmp(bytes);
                ProviderRead read = isDop ? (sizeOk ? readSidecarDop(bytes, ref.version) : ProviderRead()) : readSidecarXmp(xdoc, ref.version);
                if (read.source.isEmpty()) { entries.push_back({ref.name, QString(), false}); continue; }
                if (!isDop && providers.contains("lightcraft")) { const ProviderRead lc = readSidecarLightcraft(xdoc, ref.version); if (!lc.source.isEmpty()) reads.push_back(lc); }
                if (!providers.contains(read.source)) { if (read.source == "darktable" && providers.contains("xmp")) read.source = "xmp"; else continue; }
                entries.push_back({ref.name, read.source, true}); reads.push_back(read);
            }
            LibraryResult r = mergeReads(reads, providers); r.sidecars = entries;
            QJsonObject o; o["image"] = QDir(root).relativeFilePath(dir + "/" + image);
            QJsonArray sc; for (const auto& e : r.sidecars) sc.append(QJsonArray{e.name, e.source, e.readable}); o["sidecars"] = sc;
            o["main"] = r.mainSource; o["gps"] = QJsonArray{opt(r.latitude), opt(r.longitude), r.gpsSource};
            QJsonArray vs;
            for (const LibraryVersion& v : r.versions) {
                QJsonObject j; j["version"] = v.version; j["name"] = opt(v.name); j["rating"] = opt(v.rating); j["rejected"] = opt(v.rejected);
                j["edited"] = opt(v.edited); j["picked"] = opt(v.picked); j["title"] = opt(v.title); j["description"] = opt(v.description);
                j["creator"] = opt(v.creator); j["rights"] = opt(v.rights); j["labels"] = v.labels;
                QJsonArray kw; for (const QString& k : v.keywords) kw.append(k); j["keywords"] = kw;
                j["sources"] = v.sources; vs.append(j);
            }
            o["versions"] = vs;
            out << QJsonDocument(o).toJson(QJsonDocument::Compact) << "\n";
        }
    }
    return 0;
}

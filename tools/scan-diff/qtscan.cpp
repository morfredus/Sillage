// Qt side: morfPhoto's ORIGINAL scanFolder on a folder, one JSON line per file or sidecar.
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTextStream>
#include "morfphoto/PhotoScanner.h"
using namespace morfphoto;
int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTextStream out(stdout);
    out.setEncoding(QStringConverter::Utf8);
    const ScanResult r = scanFolder(QString::fromLocal8Bit(argv[1]), true, nullptr, true);
    out << "{\"completed\":" << (r.completed ? "true" : "false") << "}\n";
    for (const FileInfo& f : r.files) {
        QJsonObject o{{"kind", "file"}, {"path", f.path}, {"directory", f.directory}, {"filename", f.filename},
                      {"ext", f.extension}, {"type", f.fileType}, {"size", f.size}, {"mtime", f.mtime},
                      {"symlink", f.isSymlink}};
        out << QJsonDocument(o).toJson(QJsonDocument::Compact) << "\n";
    }
    for (const SidecarFile& s : r.sidecars) {
        QJsonObject o{{"kind", "sidecar"}, {"directory", s.directory}, {"name", s.name}, {"size", s.size}, {"mtime", s.mtime}};
        out << QJsonDocument(o).toJson(QJsonDocument::Compact) << "\n";
    }
    return 0;
}

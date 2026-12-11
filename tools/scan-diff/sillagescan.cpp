// sillage side: the same output from sillage's scanner.
#include <iostream>
#include <nlohmann/json.hpp>
#include "sillage/scanner.h"
using namespace sillage;
using nlohmann::json;
int main(int, char** argv) {
    const ScanResult r = scanFolder(argv[1]);
    std::cout << json{{"completed", r.completed}}.dump() << "\n";
    for (const FileEntry& f : r.files)
        std::cout << json{{"kind", "file"}, {"path", f.path}, {"directory", f.directory}, {"filename", f.filename},
                          {"ext", f.extension}, {"type", f.fileType}, {"size", f.size}, {"mtime", f.mtime},
                          {"symlink", f.isSymlink}}.dump() << "\n";
    for (const SidecarFile& s : r.sidecars)
        std::cout << json{{"kind", "sidecar"}, {"directory", s.directory}, {"name", s.name}, {"size", s.size},
                          {"mtime", s.mtime}}.dump() << "\n";
    return 0;
}

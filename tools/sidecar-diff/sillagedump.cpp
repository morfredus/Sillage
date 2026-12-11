// Differential harness, sillage side: the same job with the sidecar readers of the engine.
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <set>
#include <sstream>
#include "sillage/sidecars.h"
using namespace sillage;
namespace fs = std::filesystem;
using json = nlohmann::json;
static const std::set<std::string> kImageExt = {"jpg","jpeg","png","tif","tiff","arw","cr2","cr3","nef","orf","rw2","raf","dng","heic","heif","webp","gif","bmp","pef","srw"};
static std::string lower(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a'); return s; }
template <class T> static json opt(const std::optional<T>& v) { return v ? json(*v) : json(nullptr); }
static std::string u8(const fs::path& p) { auto s = p.u8string(); return std::string(s.begin(), s.end()); }
int main(int, char** argv) {
    const fs::path root = fs::u8path(argv[1]);
    std::vector<fs::path> dirs{root};
    for (auto& e : fs::recursive_directory_iterator(root)) if (e.is_directory()) dirs.push_back(e.path());
    std::sort(dirs.begin(), dirs.end(), [](const fs::path& a, const fs::path& b) { return u8(a) < u8(b); });
    const std::vector<std::string>& providers = knownProviders();
    std::ios::sync_with_stdio(false);
    for (const fs::path& dir : dirs) {
        std::vector<SidecarFile> sidecars; std::vector<std::string> images;
        std::vector<fs::directory_entry> files;
        for (auto& e : fs::directory_iterator(dir)) if (e.is_regular_file()) files.push_back(e);
        std::sort(files.begin(), files.end(), [](auto& a, auto& b) { return u8(a.path().filename()) < u8(b.path().filename()); });
        const std::string dirName = u8(dir);
        for (auto& e : files) {
            const std::string n = u8(e.path().filename()); const std::string ln = lower(n);
            if (ln.size() > 4 && (ln.substr(ln.size() - 4) == ".xmp" || ln.substr(ln.size() - 4) == ".dop")) sidecars.push_back({dirName, n, 0, 0});
            else { const auto dot = ln.rfind('.'); if (dot != std::string::npos && kImageExt.count(ln.substr(dot + 1))) images.push_back(n); }
        }
        std::set<std::string> low; for (auto& i : images) low.insert(lower(i));
        for (const std::string& image : images) {
            const auto refs = matchSidecars(image, dirName, sidecars, low);
            if (refs.empty()) continue;
            const LibraryResult r = readLibrary(refs, providers, [](const SidecarRef& ref) -> std::optional<std::string> {
                std::ifstream f(fs::u8path(ref.path), std::ios::binary); if (!f) return std::nullopt;
                std::string bytes; bytes.resize(16 * 1024 * 1024 + 1); f.read(bytes.data(), std::streamsize(bytes.size())); bytes.resize(size_t(f.gcount())); return bytes; });
            json o; { std::string rel = u8(fs::relative(fs::u8path(dirName) / fs::u8path(image), root)); for (char& c : rel) if (c == '\\') c = '/'; o["image"] = rel; }
            json sc = json::array(); for (auto& e : r.sidecars) sc.push_back({e.name, e.source, e.readable}); o["sidecars"] = sc;
            o["main"] = r.mainSource; o["gps"] = {opt(r.latitude), opt(r.longitude), r.gpsSource};
            json vs = json::array();
            for (auto& v : r.versions) {
                json j; j["version"] = v.version; j["name"] = opt(v.name); j["rating"] = opt(v.rating); j["rejected"] = opt(v.rejected); j["edited"] = opt(v.edited);
                j["picked"] = opt(v.picked); j["title"] = opt(v.title); j["description"] = opt(v.description); j["creator"] = opt(v.creator); j["rights"] = opt(v.rights);
                j["labels"] = v.labels; j["keywords"] = v.keywords; j["sources"] = v.sources; vs.push_back(j);
            }
            o["versions"] = vs;
            std::cout << o.dump() << "\n";
        }
    }
}

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// sillage-cli: a client of the engine like any other. Every command builds one JSON request and
// hands it to the same dispatcher a host would call (Engine::call); no calculation lives here.
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#include "sillage/engine.h"
#include "sillage/indexer.h"
#include "sillage/scanner.h"
#include "sillage/text.h"
#include "sillage/version.h"

namespace {

using json = nlohmann::json;

const char* kUsage = R"(sillage-cli - photographic practice analysis (engine without a graphical interface)

  sillage-cli --version
  sillage-cli serve --stdio [--dataset FILE]     one JSON request per line in, one response per line out
  sillage-cli call [--dataset FILE] [REQUEST]    one JSON request (argument or standard input)
  sillage-cli index CATALOG --root DIR [--folder DIR]... [--provider NAME]... [--prefer NAME] [--digikam DB [--digikam-root FROM=TO]...]
        [--darktable library.db [--darktable-root FROM=TO]...] [--lightroom CATALOG.lrcat [--lightroom-root FROM=TO]...] [--full] [--exiftool FILE]
                                                  index photo folders into a catalog (SQLite file)
  sillage-cli describe
  sillage-cli count|summary|profile|profile-by-context|gear|af-map|quality|keyword-usage --dataset FILE|--catalog FILE [--context-rules FILE] [filters]
  sillage-cli histogram --dataset FILE --dim NAME [filters]
  sillage-cli matrix --dataset FILE --rows NAME --cols NAME [--measure NAME] [filters]

--catalog reads the photos straight from a catalog made by sillage or morfPhoto (no JSON in between).
--context-rules reads a JSON file of keyword rules (see docs/en/API.md): the context of every photo then follows them.
Providers of `index` (best first, repeatable): darktable, xmp, dxo, lightcraft, rawtherapee, art; none switches the library off.
`index` prints its counts as JSON; progress goes to the error output.

Filters (repeatable): --filter NAME=a,b   --filter focal_length=33:60   --from YEAR   --to YEAR
                      --exclude-camera NAME   --owned-camera NAME
Output: the result as JSON; --raw prints the whole response. Exit code 0 on success, 1 when the
engine answers with an error, 2 on a usage mistake.
)";

std::string readFile(const std::string& path, bool& ok) {
    std::ifstream f(path, std::ios::binary);
    ok = static_cast<bool>(f);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

// "a,b,c" as a list; nothing after the last separator, and an empty text is an empty list.
std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out = sillage::text::split(s, sep);
    if (!out.empty() && out.back().empty()) out.pop_back();
    return out;
}

int usageError(const std::string& message) {
    std::cerr << "sillage-cli: " << message << "\n\n" << kUsage;
    return 2;
}

bool loadDataset(sillage::Engine& engine, const std::string& path) {
    bool ok = false;
    const std::string text = readFile(path, ok);
    if (!ok) {
        std::cerr << "sillage-cli: cannot read " << path << "\n";
        return false;
    }
    const sillage::LoadReport report = engine.loadDatasetJson(text);
    if (!report.ok) {
        std::cerr << "sillage-cli: " << report.error << "\n";
        return false;
    }
    for (const std::string& w : report.warnings) std::cerr << "sillage-cli: warning: " << w << "\n";
    return true;
}

// `index`: one pass over folders into a catalog. The catalog and the folders it watches persist; a folder given
// with --folder is added (under --root, which is also the only place files may be read from).
int runIndexCommand(const std::vector<std::string>& args) {
    if (args.size() < 2 || args[1].rfind("--", 0) == 0) return usageError("index needs a catalog file");
    sillage::IndexOptions options;
    std::vector<std::string> folders;
    for (std::size_t i = 2; i < args.size(); ++i) {
        const std::string& a = args[i];
        const auto value = [&]() -> std::string { return i + 1 < args.size() ? args[++i] : std::string(); };
        if (a == "--root") options.roots.push_back(sillage::normalizedPath(value()));
        else if (a == "--folder") folders.push_back(sillage::normalizedPath(value()));
        else if (a == "--provider") options.providers.push_back(value());
        else if (a == "--prefer") options.preferredSidecar = value();
        else if (a == "--digikam") options.digikamDb = value();
        else if (a == "--digikam-root") {
            // FROM=TO: the collection as digiKam writes it, and where it is on this machine.
            const std::string v = value();
            const std::size_t eq = v.find('=');
            if (eq == std::string::npos || eq == 0 || eq + 1 >= v.size()) return usageError("--digikam-root needs FROM=TO");
            options.digikamRoots.emplace_back(v.substr(0, eq), v.substr(eq + 1));
        }
        else if (a == "--darktable") options.darktableDb = value();
        else if (a == "--darktable-root") {
            // FROM=TO: the beginning of a folder as darktable writes it, and where it is on this machine.
            const std::string v = value();
            const std::size_t eq = v.find('=');
            if (eq == std::string::npos || eq == 0 || eq + 1 >= v.size()) return usageError("--darktable-root needs FROM=TO");
            options.darktableRoots.emplace_back(v.substr(0, eq), v.substr(eq + 1));
        }
        else if (a == "--lightroom") options.lightroomCatalog = value();
        else if (a == "--lightroom-root") {
            // FROM=TO: the beginning of a folder as Lightroom writes it, and where it is on this machine.
            const std::string v = value();
            const std::size_t eq = v.find('=');
            if (eq == std::string::npos || eq == 0 || eq + 1 >= v.size()) return usageError("--lightroom-root needs FROM=TO");
            options.lightroomRoots.emplace_back(v.substr(0, eq), v.substr(eq + 1));
        }
        else if (a == "--full") options.full = true;
        else if (a == "--exiftool") options.exif.binary = value();
        else return usageError("unknown option: " + a);
    }
    std::string error;
    auto db = sillage::Database::open(args[1], sillage::Database::Mode::ReadWrite, &error);
    if (!db || !db->migrate(&error)) {
        std::cerr << "sillage-cli: " << error << "\n";
        return 1;
    }
    sillage::Catalog catalog(*db);
    for (const std::string& folder : folders) {
        if (options.roots.empty()) return usageError("--folder needs a --root to read from");
        // The root that holds the folder; the first one is taken when several do.
        std::string root = options.roots.front();
        for (const std::string& r : options.roots)
            if (sillage::isWithinRoots(folder, {r})) { root = r; break; }
        if (catalog.addFolder(folder, root, "", true, "") == 0) {
            std::cerr << "sillage-cli: cannot add " << folder << ": " << catalog.error() << "\n";
            return 1;
        }
    }
    if (options.roots.empty()) {
        // No root given: the roots of the folders already in the catalog.
        for (const sillage::FolderRow& f : catalog.activeFolders()) options.roots.push_back(f.rootPath);
    }
    options.trigger = "cli";
    std::int64_t lastShown = 0;
    options.progress = [&](const sillage::IndexProgress& p) {
        if (p.phase == "counting" && p.foldersDone == 0) std::cerr << "counting the photos...\n";
        if (p.filesSeen - lastShown >= 100) {
            lastShown = p.filesSeen;
            std::cerr << p.filesSeen << " / " << p.filesTotal << " photos\n";
        }
    };
    const sillage::IndexResult r = sillage::runIndex(catalog, options);
    for (const std::string& w : r.warnings) std::cerr << "sillage-cli: warning: " << w << "\n";
    if (!r.error.empty()) {
        std::cerr << "sillage-cli: " << r.error << "\n";
        return 1;
    }
    std::cout << json{{"state", r.state}, {"seen", r.counts.seen}, {"created", r.counts.created}, {"updated", r.counts.updated},
                      {"missing", r.counts.missing}, {"unavailable", r.counts.unavailable}, {"errors", r.counts.errors}, {"write_failures", r.writeFailures}}.dump(2) << "\n";
    return r.state == "done" ? 0 : 1;
}

// Reads the photos straight from a catalog, with morfPhoto's own query: no JSON dataset in between.
bool loadCatalog(sillage::Engine& engine, const std::string& path) {
    std::string error;
    auto db = sillage::Database::open(path, sillage::Database::Mode::ReadOnly, &error);
    if (!db) {
        std::cerr << "sillage-cli: " << error << "\n";
        return false;
    }
    const sillage::LoadResult loaded = sillage::loadDataset(*db);
    if (!loaded.dataset) {
        std::cerr << "sillage-cli: " << loaded.error << "\n";
        return false;
    }
    for (const std::string& w : loaded.warnings) std::cerr << "sillage-cli: warning: " << w << "\n";
    engine.load(loaded.dataset);
    return true;
}

}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    // The line protocol is exactly one "\n" per message: no "\r\n" translation on the pipes.
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    std::vector<std::string> args(argv + 1, argv + argc);
    if (args.empty() || args[0] == "--help" || args[0] == "-h") {
        std::cout << kUsage;
        return args.empty() ? 2 : 0;
    }
    if (args[0] == "--version") {
        std::cout << "sillage " << sillage::version() << " (build " << sillage::build() << ", api " << sillage::Engine::kApiVersion << ")\n";
        return 0;
    }

    if (args[0] == "index") return runIndexCommand(args);
    const std::string command = args[0];
    std::string datasetPath, catalogPath, rulesPath, rawRequest;
    json query = json::object();
    std::string op = command;   // "keyword-usage" is the operation "keyword_usage"
    std::replace(op.begin(), op.end(), '-', '_');
    json request = {{"v", sillage::Engine::kApiVersion}, {"op", op}};
    bool raw = false, stdio = false;
    for (std::size_t i = 1; i < args.size(); ++i) {
        const std::string& a = args[i];
        const auto value = [&]() -> const std::string& {
            static const std::string none;
            return i + 1 < args.size() ? args[++i] : none;
        };
        if (a == "--dataset") datasetPath = value();
        else if (a == "--catalog") catalogPath = value();
        else if (a == "--context-rules") rulesPath = value();
        else if (a == "--raw") raw = true;
        else if (a == "--stdio") stdio = true;
        else if (a == "--dim") request["dim"] = value();
        else if (a == "--rows") request["rows"] = value();
        else if (a == "--cols") request["cols"] = value();
        else if (a == "--measure") request["measure"] = value();
        else if (a == "--from") query["filters"]["year"]["from"] = std::atoi(value().c_str());
        else if (a == "--to") query["filters"]["year"]["to"] = std::atoi(value().c_str());
        else if (a == "--exclude-camera") query["excluded_cameras"].push_back(value());
        else if (a == "--owned-camera") query["owned_cameras"].push_back(value());
        else if (a == "--filter") {
            const std::string spec = value();
            const std::size_t eq = spec.find('=');
            if (eq == std::string::npos) return usageError("--filter wants NAME=value[,value]");
            const std::string name = spec.substr(0, eq), values = spec.substr(eq + 1);
            if (values.find(':') != std::string::npos && name != "camera" && name != "lens") {  // a numeric range
                const std::vector<std::string> ends = split(values, ':');
                if (ends.size() != 2) return usageError("a range is written min:max");
                query["filters"][name].push_back({{"min", std::atof(ends[0].c_str())}, {"max", std::atof(ends[1].c_str())}});
            } else {
                query["filters"][name] = split(values, ',');
            }
        } else if (command == "call" && rawRequest.empty() && !a.empty() && a[0] != '-') rawRequest = a;
        else return usageError("unknown option: " + a);
    }

    sillage::Engine engine;
    if (!rulesPath.empty()) {
        bool ok = false;
        const std::string text = readFile(rulesPath, ok);
        sillage::ContextRules rules;
        std::string why;
        if (!ok) {
            std::cerr << "sillage-cli: cannot read " << rulesPath << "\n";
            return 1;
        }
        if (!sillage::contextRulesFromJson(text, rules, &why)) {
            std::cerr << "sillage-cli: " << rulesPath << ": " << why << "\n";
            return 1;
        }
        engine.setContextRules(std::move(rules));
    }
    if (!datasetPath.empty() && !loadDataset(engine, datasetPath)) return 1;
    if (!catalogPath.empty() && !loadCatalog(engine, catalogPath)) return 1;

    if (command == "serve") {
        if (!stdio) return usageError("serve needs --stdio");
        std::string line;
        while (std::getline(std::cin, line)) {
            if (line.empty()) continue;
            std::cout << engine.call(line) << "\n" << std::flush;
        }
        return 0;
    }
    if (command == "call") {
        if (rawRequest.empty()) rawRequest.assign(std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>());
        const std::string answer = engine.call(rawRequest);
        std::cout << answer << "\n";
        return json::parse(answer, nullptr, false).value("ok", false) ? 0 : 1;
    }
    if (command != "describe" && command != "count" && command != "summary" && command != "profile" && command != "profile-by-context" && command != "gear" && command != "af-map" && command != "quality" && command != "keyword-usage" && command != "histogram" && command != "matrix")
        return usageError("unknown command: " + command);
    if (!query.empty()) request["query"] = query;

    const json response = json::parse(engine.call(request.dump()));
    if (response.value("ok", false)) {
        std::cout << (raw ? response : response["result"]).dump(2) << "\n";
        return 0;
    }
    std::cerr << "sillage-cli: " << response["error"].value("message", "error") << "\n";
    if (raw) std::cout << response.dump(2) << "\n";
    return 1;
}

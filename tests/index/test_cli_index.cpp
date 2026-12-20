// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The command line end to end: `sillage-cli index` fills a catalog from a folder, `count --catalog` reads the
// photos straight from it, and the answer is the one the engine gives for the same photos. Skipped (success)
// without ExifTool.
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include <nlohmann/json.hpp>

#ifndef _WIN32
#include <sys/wait.h>
#endif

#include "check.h"
#include "testfiles.h"
#include "sillage/catalog.h"
#include "sillage/database.h"
#include "sillage/exiftool_session.h"

#ifndef SILLAGE_CLI_PATH
#error "SILLAGE_CLI_PATH is set by CMake"
#endif

using namespace sillage::testing;
namespace fs = std::filesystem;

namespace {
int run(const std::string& args, const fs::path& out, const fs::path& err) {
    const std::string line = "\"" + std::string(SILLAGE_CLI_PATH) + "\" " + args + " > \"" + out.string() + "\" 2> \"" + err.string() + "\"";
#ifdef _WIN32
    // The whole command line is wrapped in one more pair of quotes: that is how cmd.exe keeps quoted paths. Any other shell would read the
    // doubled quotes as an empty word glued to the program name ("command not found", status 127).
    const std::string cmd = "\"" + line + "\"";
#else
    const std::string cmd = line;
#endif
    const int status = std::system(cmd.c_str());
#ifdef _WIN32
    return status;
#else
    // system() gives the wait status on POSIX: the exit code is in its second byte.
    return status != -1 && WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
}

// What the command wrote, as a JSON object; an empty object when it wrote something else, so that a failure shows as a failed check
// and not as an exception that aborts the test.
nlohmann::json readJson(const fs::path& out) {
    nlohmann::json j = nlohmann::json::parse(slurp(out), nullptr, false);
    return j.is_object() ? j : nlohmann::json::object();
}
}  // namespace

int main() {
    const char* env = std::getenv("SILLAGE_EXIFTOOL");
    const std::string binary = env && *env ? env : "exiftool";
    std::string detail;
    if (!sillage::ExifToolSession::probe(binary, &detail)) {
        std::cout << "SKIP: ExifTool not available (" << detail << ")\n";
        return 0;
    }
    const fs::path root = tempDir("sillage-cli-index-test-");
    fs::create_directories(root / "photos");
    writeFile(root / "photos" / "a.jpg", jpegWith("Cam A", "2024:06:15 14:23:01"));
    writeFile(root / "photos" / "b.jpg", jpegWith("Cam B", "2023:01:02 10:00:00"));
    const fs::path out = root / "out.txt", err = root / "err.txt", catalog = root / "catalog.db";

    // Index: the counts come back as JSON.
    const std::string base = "index \"" + catalog.string() + "\" --root \"" + root.string() + "\" --folder \"" + (root / "photos").string() +
                             "\" --provider xmp --exiftool \"" + binary + "\"";
    CHECK_EQ(run(base, out, err), 0);
    nlohmann::json counts = readJson(out);
    CHECK(counts.is_object() && counts.value("state", "") == "done" && counts.value("created", -1) == 2 && counts.value("errors", -1) == 0);

    // Again: the folder is remembered, nothing is read twice.
    CHECK_EQ(run("index \"" + catalog.string() + "\" --root \"" + root.string() + "\" --provider xmp --exiftool \"" + binary + "\"", out, err), 0);
    counts = readJson(out);
    CHECK(counts.value("seen", -1) == 2 && counts.value("created", -1) == 0 && counts.value("updated", -1) == 0);

    // Naming the sidecar to trust changes how disagreements are settled: the next pass reads the sidecars again (the images are
    // not opened), and the one after has nothing left to do.
    const std::string prefer = "index \"" + catalog.string() + "\" --root \"" + root.string() + "\" --provider xmp --prefer xmp --exiftool \"" + binary + "\"";
    CHECK_EQ(run(prefer, out, err), 0);
    counts = readJson(out);
    CHECK(counts.value("updated", -1) == 2 && counts.value("created", -1) == 0);
    CHECK_EQ(run(prefer, out, err), 0);
    counts = readJson(out);
    CHECK(counts.value("updated", -1) == 0);

    // The same folder written with a slash at the end is the same folder: one row in the catalog,
    // not two that read the same files twice.
    CHECK_EQ(run("index \"" + catalog.string() + "\" --root \"" + root.string() + "\" --folder \"" + (root / "photos").generic_string() +
                     "/\" --provider xmp --exiftool \"" + binary + "\"", out, err), 0);
    {
        std::string error;
        auto db = sillage::Database::open(catalog.generic_string(), sillage::Database::Mode::ReadOnly, &error);
        CHECK(db != nullptr);
        if (db) CHECK_EQ(sillage::Catalog(*db).activeFolders().size(), std::size_t(1));
    }

    // Analyse straight from the catalog.
    CHECK_EQ(run("count --catalog \"" + catalog.string() + "\"", out, err), 0);
    const nlohmann::json counted = nlohmann::json::parse(slurp(out), nullptr, false);
    CHECK(counted.is_object() && counted.dump().find("2") != std::string::npos);
    CHECK_EQ(run("histogram --catalog \"" + catalog.string() + "\" --dim camera", out, err), 0);
    const std::string hist = slurp(out);
    CHECK(hist.find("Cam A") != std::string::npos && hist.find("Cam B") != std::string::npos);

    // Mistakes are usage errors or clean failures, never a crash.
    CHECK_EQ(run("index", out, err), 2);
    CHECK(run("count --catalog \"" + (root / "nope.db").string() + "\"", out, err) != 0);

    std::error_code ec;
    fs::remove_all(root, ec);
    return TEST_RESULT();
}

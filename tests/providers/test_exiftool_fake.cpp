// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The ExifTool session against a stand-in written by the test: a shell script that speaks the -stay_open
// protocol (arguments one per line, `-executeN`, answer, `{readyN}`). It proves the process handling
// (start, write, read with a timeout, kill, restart) on any POSIX machine, with or without ExifTool.
// Not built on Windows, where there is no /bin/sh to run it; the real-ExifTool test covers that side.
#include <sys/stat.h>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "check.h"
#include "testfiles.h"
#include "sillage/exiftool_session.h"

using namespace sillage::testing;

using namespace sillage;
namespace fs = std::filesystem;

int main() {
    const fs::path dir = tempDir("sillage-fake-exiftool-");
    const fs::path script = dir / "fake-exiftool";
    {
        std::ofstream f(script);
        f << R"(#!/bin/sh
# Stand-in for ExifTool: -ver, -stay_open (numbered executes), and the one-shot argument stream.
if [ "$1" = "-ver" ]; then echo 13.00; exit 0; fi
path=""; executed=0
while IFS= read -r line; do
  case "$line" in
    -execute*)
      num="${line#-execute}"; executed=1
      case "$path" in
        *hang*) exec sleep 30 ;;
        *gone*) exit 3 ;;
        *error*) printf '[{"SourceFile":"%s","Error":"File format error"}]\n' "$path" ;;
        *) printf '[{"SourceFile":"%s","Model":"Fake","ISO":100}]\n' "$path" ;;
      esac
      printf '{ready%s}\n' "$num"; path="" ;;
    -stay_open) read -r v; [ "$v" = "False" ] && exit 0 ;;
    -*) ;;
    *) path="$line" ;;
  esac
done
# One-shot run: the input ended, so run on the arguments received.
if [ "$executed" = 0 ] && [ -n "$path" ]; then printf '[{"SourceFile":"%s","Model":"Fake","ISO":100}]\n' "$path"; fi
)";
    }
    chmod(script.c_str(), 0755);
    const std::string bin = script.string();

    std::string detail;
    CHECK(ExifToolSession::probe(bin, &detail));
    CHECK_EQ(detail, std::string("ExifTool 13.00"));

    // Persistent mode: many files in a row, the answers stay in step, a marker lookalike in a name is harmless.
    {
        ExifSessionOptions o;
        o.binary = bin;
        ExifToolSession s(o);
        for (int i = 0; i < 50; ++i) {
            const ExifRecord r = s.extract("/p/photo " + std::to_string(i) + (i == 7 ? " {ready8} x" : "") + ".jpg");
            CHECK(r.ok);
            CHECK(r.model && *r.model == "Fake" && r.iso && *r.iso == 100);
        }
        const ExifRecord e = s.extract("/p/error.jpg");   // an error answer, still in step afterwards
        CHECK(!e.ok && e.error.find("File format error") != std::string::npos);
        CHECK(s.extract("/p/after.jpg").ok);
    }

    // One process per file: the arguments go through the input, the answer comes at the end of the output.
    {
        ExifSessionOptions o;
        o.binary = bin;
        o.stayOpen = false;
        ExifToolSession s(o);
        for (int i = 0; i < 3; ++i) CHECK(s.extract("/p/caf\xC3\xA9 " + std::to_string(i) + ".jpg").ok);
    }

    // The process dies while answering: that file fails, the next starts a new process and works.
    {
        ExifSessionOptions o;
        o.binary = bin;
        ExifToolSession s(o);
        CHECK(s.extract("/p/one.jpg").ok);
        CHECK(!s.extract("/p/gone.jpg").ok);
        CHECK(s.extract("/p/two.jpg").ok);
    }

    // The process stops answering: after the timeout the file fails and the next one works.
    {
        ExifSessionOptions o;
        o.binary = bin;
        o.timeoutMs = 300;
        ExifToolSession s(o);
        CHECK(s.extract("/p/one.jpg").ok);
        const ExifRecord h = s.extract("/p/hang.jpg");
        CHECK(!h.ok && h.error.find("no answer") != std::string::npos);
        CHECK(s.extract("/p/two.jpg").ok);
    }

    std::error_code ec;
    fs::remove_all(dir, ec);
    return TEST_RESULT();
}

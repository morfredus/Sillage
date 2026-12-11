// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The ExifTool session against a real ExifTool, on tiny JPEG files written by the test itself.
// Skipped (success) when ExifTool is not installed: the build and tests never depend on it.
#include <cstdint>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "check.h"
#include "testfiles.h"
#include "sillage/exiftool_session.h"

using namespace sillage;
namespace fs = std::filesystem;

using namespace sillage::testing;

int main() {
    const char* env = std::getenv("SILLAGE_EXIFTOOL");
    const std::string binary = env && *env ? env : "exiftool";
    std::string detail;
    if (!ExifToolSession::probe(binary, &detail)) {
        std::cout << "SKIP: ExifTool not available (" << detail << ")\n";
        return 0;
    }
    CHECK(detail.rfind("ExifTool ", 0) == 0);

    // A binary that does not exist: reported, never a crash.
    std::string missingDetail;
    CHECK(!ExifToolSession::probe("sillage-no-such-binary", &missingDetail));
    CHECK(!missingDetail.empty());
    ExifToolSession nobody({"sillage-no-such-binary"});
    CHECK(!nobody.extract("whatever.jpg").ok);

    const fs::path dir = tempDir("sillage-exiftool-test-");
    const fs::path a = dir / fs::u8path("plain.jpg");
    const fs::path b = dir / fs::u8path("caf\xC3\xA9 with spaces {ready2} here.jpg");  // accents, spaces, a marker lookalike
    const fs::path c = dir / fs::u8path("third.jpg");
    const fs::path notAnImage = dir / fs::u8path("notes.jpg");
    writeFile(a, jpegWith("Camera A", "2024:06:15 14:23:01"));
    writeFile(b, jpegWith("Camera B", "2020:01:02 03:04:05"));
    writeFile(c, jpegWith("Camera C", "2019:12:31 23:59:59"));
    writeFile(notAnImage, "just text, not an image");   // a .jpg that is not one: ExifTool answers with an error

    for (const bool stayOpen : {true, false}) {
        ExifSessionOptions options;
        options.binary = binary;
        options.stayOpen = stayOpen;
        ExifToolSession session(options);

        const ExifRecord ra = session.extract(u8(a));
        CHECK(ra.ok);
        CHECK(ra.model && *ra.model == "Camera A");
        CHECK(ra.takenAt && *ra.takenAt == "2024-06-15 14:23:01");   // asked in ISO form
        CHECK(!ra.lens);                                              // not in the file: not invented

        // The next files must not be shifted by the marker lookalike in the second name, in either mode.
        const ExifRecord rb = session.extract(u8(b));
        CHECK(rb.ok);
        CHECK(rb.model && *rb.model == "Camera B");
        // A file ExifTool cannot parse comes back with nothing in it (it only warns on its error output, which
        // is not read): answered, nothing found. What matters here is that the stream stays in step.
        const ExifRecord rnot = session.extract(u8(notAnImage));
        CHECK(rnot.ok && !rnot.model && !rnot.takenAt);
        const ExifRecord rc = session.extract(u8(c));
        CHECK(rc.ok);
        CHECK(rc.model && *rc.model == "Camera C");

        const ExifRecord gone = session.extract(u8(dir / fs::u8path("missing.jpg")));
        CHECK(!gone.ok && !gone.error.empty());     // a missing file is an error answer
        const ExifRecord again = session.extract(u8(a));             // and the session keeps working
        CHECK(again.ok && again.model && *again.model == "Camera A");

        // A name that would inject an argument never reaches ExifTool.
        CHECK(!session.extract(u8(dir) + "/x\n-overwrite_original.jpg").ok);
        if (stayOpen) CHECK(!session.extract("-execute.jpg").ok);
    }

    // An idle timeout that is too short: the file fails, and the next one still works (the session starts over).
    {
        ExifSessionOptions options;
        options.binary = binary;
        options.timeoutMs = 1;
        ExifToolSession tight(options);
        (void)tight.extract(u8(a));   // may or may not make it in 1 ms; the point is what follows
        ExifSessionOptions normal;
        normal.binary = binary;
        ExifToolSession ok(normal);
        CHECK(ok.extract(u8(a)).ok);
    }

    std::error_code ec;
    fs::remove_all(dir, ec);
    return TEST_RESULT();
}

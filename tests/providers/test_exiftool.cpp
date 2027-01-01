// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// ExifTool provider on invented answers: arguments, protocol guards, reading, embedded XMP, and the
// three states of the resulting fields.
#include <cmath>
#include <string>

#include "check.h"
#include "sillage/exiftool.h"

using namespace sillage;

int main() {
    // Arguments
    const auto plain = exifArguments("/p/a.jpg", false);
    CHECK_EQ(plain.front(), std::string("-json"));
    CHECK_EQ(plain.back(), std::string("/p/a.jpg"));
    const auto once = exifArguments("/p/a.jpg", true);
    CHECK_EQ(once.size(), plain.size() + 1);
    CHECK_EQ(once[once.size() - 2], std::string("--"));          // one-shot run only
    bool asksAll = false;
    for (const std::string& a : plain) asksAll = asksAll || a == "-all";
    CHECK(asksAll && plain[plain.size() - 2] == "-all");            // after the numeric tags, so that their value is the one kept
    bool hasIso = false;
    for (const std::string& a : plain) hasIso = hasIso || a == "-ExifIFD:ISO#";   // never a bare -ISO#
    CHECK(hasIso);

    // The standard ISO tag first; without it, the maker note's, with Nikon's two numbers read as the second.
    CHECK(parseExifOutput(R"([{"ExifIFD:ISO":100,"Nikon:ISO":"1 3200","Composite:ISO":141}])").iso == 100);
    CHECK(parseExifOutput(R"([{"Nikon:ISO":"1 3200"}])").iso == 3200);
    CHECK(parseExifOutput(R"([{"Composite:ISO":141}])").iso == 141);

    // Protocol guards
    CHECK(exifPathProblem("/p/a.jpg", true).empty());
    CHECK(!exifPathProblem("/p/a\n-overwrite_original.jpg", true).empty());   // would inject an argument
    CHECK(!exifPathProblem("/p/a\r.jpg", false).empty());
    CHECK(!exifPathProblem("-execute.jpg", true).empty());       // a leading dash is an option in -stay_open
    CHECK(exifPathProblem("-execute.jpg", false).empty());       // one-shot runs protect it with `--`
    CHECK_EQ(exifMarkerPos("[{}]\n{ready3}\n", "{ready3}"), 5);
    CHECK_EQ(exifMarkerPos("{\"SourceFile\": \"a{ready3}b\"}\n", "{ready3}"), -1);   // a name must not end the read
    CHECK_EQ(exifMarkerPos("{ready3}", "{ready3}"), -1);          // not followed by a line end yet: wait

    // A normal answer
    const std::string ok = R"([{"SourceFile":"/p/a.jpg","DateTimeOriginal":"2024-06-15 14:23:01","Make":" FUJIFILM ",
      "Model":"X-T5","LensModel":"XF35mmF1.4 R","FocalLength":35,"FocalLengthIn35mmFormat":"52.5","FNumber":1.4,
      "ShutterSpeed":"1/250","ExposureTime":0.004,"ISO":"400","ExposureCompensation":-0.3,"Rating":3,
      "GPSLatitude":48.85,"GPSLongitude":-2.35,"Extra":"kept"}])";
    const ExifRecord r = parseExifOutput(ok);
    CHECK(r.ok);
    CHECK(r.takenAt && *r.takenAt == "2024-06-15 14:23:01");
    CHECK(r.make && *r.make == "FUJIFILM");                       // trimmed, nothing else touched
    CHECK(r.focalLength && *r.focalLength == 35.0 && r.focalLength35 && *r.focalLength35 == 52.5);   // a number as text converts
    CHECK(r.shutterText && *r.shutterText == "1/250" && r.shutterSeconds && *r.shutterSeconds == 0.004);   // both kept
    CHECK(r.iso && *r.iso == 400);
    CHECK(r.rating && *r.rating == 3);
    CHECK(r.rawJson.find("SourceFile") == std::string::npos && r.rawJson.find("Extra") != std::string::npos);

    // Unreadable files: ExifTool's error, or a text under a photo's extension. A warning alone is not one.
    CHECK(!parseExifOutput(R"([{"SourceFile":"a.jpg","Error":"File is empty"}])").ok);
    CHECK(!parseExifOutput(R"([{"SourceFile":"a.jpg","FileType":"TXT"}])").ok);
    CHECK(parseExifOutput(R"([{"SourceFile":"a.jpg","FileType":"JPEG","Warning":"JPEG format error"}])").ok);
    // The answer to `-all`, keys under their group: only the listed tags are kept, under their bare name.
    const std::string all = R"([{"SourceFile":"a.jpg","ExifTool:Error":"File is empty"}])";
    CHECK(!parseExifOutput(all).ok);
    const ExifRecord grouped = parseExifOutput(R"([{"SourceFile":"a.jpg","ExifIFD:Copy1:WhiteBalance":0,"Nikon:WhiteBalance":"Auto1",
      "ExifIFD:ISO":800,"Nikon:Copy1:ISO":801,"Composite:Copy1:FocalLength":302,"ExifIFD:FocalLength":300,"XMP-photoshop:City":"Lyon",
      "File:FileSize":"1 MB"}])");
    CHECK(grouped.rawJson.find("\"WhiteBalance\":\"Auto1\"") != std::string::npos);   // the make is listed before EXIF
    CHECK(grouped.iso && *grouped.iso == 800 && grouped.focalLength && *grouped.focalLength == 300);
    CHECK(grouped.rawJson.find("FileSize") == std::string::npos);                       // not listed
    CHECK(grouped.rawJson.find("Lyon") != std::string::npos);
    CHECK(parseExifOutput(R"([{"XMP-photoshop:City":"Lyon"}])", false).rawJson.find("Lyon") == std::string::npos);   // library off

    // Aliases, empty values, rounding
    const ExifRecord alias = parseExifOutput(R"([{"CreateDate":"2020-01-02 03:04:05","LensID":"Some lens","Model":"  ","ISO":199.5}])");
    CHECK(alias.ok && alias.takenAt && *alias.takenAt == "2020-01-02 03:04:05");   // DateTimeOriginal missing: CreateDate
    CHECK(alias.lens && *alias.lens == "Some lens");
    CHECK(!alias.model);                                          // blank is not a value
    CHECK(alias.iso && *alias.iso == 200);                        // rounded half away from zero

    // An Olympus raw has no 35 mm focal length of its own: ExifTool's computed one is used, the written one wins when there is one.
    const ExifRecord orf = parseExifOutput(R"([{"FocalLength":42,"FocalLength35efl":84.13,"ScaleFactor35efl":2.003}])");
    CHECK(orf.focalLength35 && *orf.focalLength35 == 84.13);
    const ExifRecord both = parseExifOutput(R"([{"FocalLength":42,"FocalLengthIn35mmFormat":84,"FocalLength35efl":84.13,"ScaleFactor35efl":2.003}])");
    CHECK(both.focalLength35 && *both.focalLength35 == 84);
    // Without a crop factor the computed value is the real focal length again: no equivalent. A written 0 is no value either.
    CHECK(!parseExifOutput(R"([{"FocalLength":4.6,"FocalLength35efl":4.6}])").focalLength35);
    Photo zero;
    applyExif(zero, parseExifOutput(R"([{"FocalLength":0,"FocalLengthIn35mmFormat":0,"FNumber":0,"ExposureTime":0.01,"ISO":0}])"));
    CHECK(zero.focalLength.state == State::Unusable && zero.focalLength35.state == State::Unusable);
    CHECK(zero.aperture.state == State::Unusable && zero.iso.state == State::Unusable && zero.shutterSpeedS.state == State::Known);

    // The frame of the image, to turn a crop in pixels into a share: the default crop of a raw, else the EXIF size, else the image size.
    const ExifRecord dng = parseExifOutput(R"([{"DefaultCropSize":"6000 4000","ImageWidth":6112,"ImageHeight":4064}])");
    CHECK(dng.frameWidth && *dng.frameWidth == 6000 && dng.frameHeight && *dng.frameHeight == 4000);   // not the 6112 x 4064 with the margins
    const ExifRecord jpg = parseExifOutput(R"([{"ExifImageWidth":6000,"ExifImageHeight":4000,"ImageWidth":1,"ImageHeight":1}])");
    CHECK(jpg.frameWidth && *jpg.frameWidth == 6000 && *jpg.frameHeight == 4000);
    const ExifRecord sized = parseExifOutput(R"([{"ImageWidth":"4609","ImageHeight":3457}])");
    CHECK(sized.frameWidth && *sized.frameWidth == 4609 && *sized.frameHeight == 3457);
    CHECK(!parseExifOutput(R"([{"DefaultCropSize":"6000","ImageWidth":0,"ImageHeight":4000}])").frameWidth);   // half a size, or an empty one: none
    CHECK(!parseExifOutput(R"([{"FocalLength":42}])").frameWidth && !parseExifOutput(R"([{"FocalLength":42}])").frameHeight);
    {
        // The two together: the crop ART wrote for the raw (3183 x 3183) on the frame ExifTool tells (6000 x 4000).
        const std::optional<double> share = cropShare(CropKept{true, 3183, 3183}, dng.frameWidth, dng.frameHeight);
        CHECK(share && *share > 0.42 && *share < 0.423);
    }
    bool frameAsked = false;
    for (const std::string& arg : exifArguments("x", false)) frameAsked = frameAsked || arg == "-DefaultCropSize#";
    CHECK(frameAsked);

    // digiKam: the history it writes in the file it saves (read level 7). The crop is in it, in pixels of the image it cropped; the absolute path of
    // the original is never kept. The history below is the one digiKam wrote for the raw cropped to 4452 x 3339.
    {
        const auto answer = [](const std::string& xml) {  // an ExifTool answer holding this history, the XML escaped as JSON
            std::string s;
            for (const char c : xml) s += c == '"' ? std::string("\\\"") : c == '\n' ? std::string("\\n") : c == '\\' ? std::string("\\\\") : std::string(1, c);
            return R"([{"SourceFile":"x","FocalLength":18.3,"ImageHistory":")" + s + R"("}])";
        };
        const std::string head = R"(<?xml version="1.0"?>
<history version="1">
    <file uuid="58a7" type="original">
        <fileParams fileName="Crop DigiKam.DNG" filePath="/home/someone/Photos/Crop Digikam/" fileSize="35225008"/>
    </file>
    <filter filterName="digikam:RawConverter" filterVersion="1"><params><param name="RAWQuality" value="0"/><param name="whiteBalance" value="1"/></params></filter>
)";
        const std::string crop = R"(    <filter filterName="digikam:RatioCrop" filterVersion="1"><params>
        <param name="height" value="3339"/><param name="width" value="4452"/><param name="x" value="682"/><param name="y" value="347"/></params></filter>
)";
        const ExifRecord saved = parseExifOutput(answer(head + crop + "</history>"));
        CHECK(saved.ok && saved.rawJson.find("ImageHistory") == std::string::npos && saved.rawJson.find("someone") == std::string::npos);   // no path kept
        const std::optional<DigiKamHistory> h = digikamHistory(saved.rawJson);
        CHECK(h && h->original == "Crop DigiKam.DNG" && h->crop && h->size);
        CHECK(h && (*h->crop)[0] == 682 && (*h->crop)[1] == 347 && (*h->crop)[2] == 4452 && (*h->crop)[3] == 3339);
        CHECK(h && h->size->first == 4452 && h->size->second == 3339);
        // Two crops in a row: the share is of the last (the second is made in the image the first left), the frame check is of the first.
        const std::string second = R"(    <filter filterName="digikam:Crop" filterVersion="1"><params>
        <param name="height" value="2000"/><param name="width" value="3000"/><param name="x" value="100"/><param name="y" value="50"/></params></filter>
)";
        const std::optional<DigiKamHistory> two = digikamHistory(parseExifOutput(answer(head + crop + second + "</history>")).rawJson);
        CHECK(two && two->crop && (*two->crop)[2] == 4452 && two->size && two->size->first == 3000 && two->size->second == 2000);
        // A history with no crop names its original and nothing else; a colour filter after the crop changes nothing.
        const std::optional<DigiKamHistory> none = digikamHistory(parseExifOutput(answer(head + "</history>")).rawJson);
        CHECK(none && none->original == "Crop DigiKam.DNG" && !none->crop && !none->size);
        CHECK(digikamHistory(parseExifOutput(answer(head + crop + R"(<filter filterName="digikam:BCGFilter"><params><param name="contrast" value="1"/></params></filter></history>)")).rawJson)->crop);
        // A resize before the crop: its pixels are no longer those of the original, no crop is said. After it: nothing changes.
        const std::string resize = R"(    <filter filterName="digikam:ResizeImage"><params><param name="width" value="3000"/><param name="height" value="2000"/></params></filter>
)";
        const std::optional<DigiKamHistory> resizedFirst = digikamHistory(parseExifOutput(answer(head + resize + crop + "</history>")).rawJson);
        CHECK(resizedFirst && resizedFirst->original == "Crop DigiKam.DNG" && !resizedFirst->crop);
        CHECK(digikamHistory(parseExifOutput(answer(head + crop + resize + "</history>")).rawJson)->crop);
        // A crop with a parameter missing, an original with no name, a path in the name, and a file of another program: nothing invented.
        CHECK(!digikamHistory(parseExifOutput(answer(head + R"(<filter filterName="digikam:RatioCrop"><params><param name="x" value="1"/></params></filter></history>)")).rawJson)->crop);
        CHECK(!digikamHistory(parseExifOutput(answer(R"(<history><file type="original"><fileParams filePath="/p/"/></file></history>)")).rawJson));
        CHECK(digikamHistory(parseExifOutput(answer(R"(<history><file type="original"><fileParams fileName="C:\a\b &amp; c.NEF"/></file></history>)")).rawJson)->original == "b & c.NEF");
        CHECK(!digikamHistory(R"({"FocalLength":42})") && !digikamHistory("") && !digikamHistory("garbage"));
        // Asked with every tag, it comes back under its group.
        std::string asked = answer(head + crop + "</history>");
        asked.replace(asked.find("\"ImageHistory\""), 14, "\"XMP-digiKam:ImageHistory\"");
        CHECK(digikamHistory(parseExifOutput(asked).rawJson)->crop);
    }

    // Failures
    CHECK(!parseExifOutput("").ok);
    CHECK(!parseExifOutput("not json").ok);
    CHECK(!parseExifOutput("[]").ok);
    const ExifRecord err = parseExifOutput(R"([{"SourceFile":"/p/a.jpg","Error":"File is empty"}])");
    CHECK(!err.ok && err.error.find("File is empty") != std::string::npos);

    // Embedded XMP
    const ExifRecord e = parseExifOutput(R"([{"SourceFile":"x","Rating":-1,"Label":"Green",
      "HierarchicalSubject":["Nature|Birds","darktable|format|raw",2024],"Title":"T","Creator":["A","B"],"Rights":" (c) "}])");
    const ProviderRead emb = readEmbedded(e.rawJson);
    CHECK_EQ(emb.source, std::string("file"));
    CHECK(emb.rejected && *emb.rejected && !emb.rating);          // -1 is a rejection, not zero stars
    CHECK_EQ(emb.labels, static_cast<int>(LabelGreen));
    CHECK(emb.hasKeywords && emb.keywords.size() == 2);           // darktable's own tag dropped; a number reads as text
    CHECK_EQ(emb.keywords[0], std::string("Nature | Birds"));
    CHECK_EQ(emb.keywords[1], std::string("2024"));
    CHECK(emb.title && *emb.title == "T");
    CHECK(emb.creator && *emb.creator == "A, B");
    CHECK(emb.rights && *emb.rights == "(c)");
    CHECK(readEmbedded(R"({"Make":"X"})").source.empty());        // nothing of the library: no provider
    CHECK(readEmbedded("garbage").source.empty());

    // The three states
    Photo p;
    applyExif(p, r);
    CHECK(p.camera.isKnown() && p.camera.value == "X-T5");
    CHECK(p.takenAt.isKnown());
    CHECK(p.iso.isKnown() && p.iso.value == 400.0);
    CHECK(p.shutterSpeedS.isKnown());
    Photo gaps;
    applyExif(gaps, alias);
    CHECK(gaps.camera.state == State::Absent);                    // ExifTool answered, the field is not there
    CHECK(gaps.focalLength.state == State::Absent);
    Photo failed;
    applyExif(failed, err);
    CHECK(failed.camera.state == State::Unusable);                // the file exists, ExifTool could not tell
    CHECK(failed.takenAt.state == State::Unusable);
    Photo badDate;
    applyExif(badDate, parseExifOutput(R"([{"DateTimeOriginal":"0000:00:00 00:00:00"}])"));
    CHECK(badDate.takenAt.state == State::Unusable);              // a date that cannot be understood

    // Where the AF area was, as the picture is viewed. Values as ExifTool returns them for real files.
    const auto af = [](const char* raw) {
        Photo photo;
        applyShootingExtras(photo, raw);
        return photo;
    };
    const auto near = [](const Value<double>& v, double expected) { return v.isKnown() && std::fabs(v.value - expected) < 0.001; };
    const Photo sony = af(R"({"Orientation":8,"FocusLocation":"7008 4672 3701 2336","FocusFrameSize":"1073 808 257","AFAreaMode":"Flexible Spot"})");
    CHECK(near(sony.afX, 0.5) && near(sony.afY, 1 - 3701.0 / 7008) && sony.afPortrait.value);
    CHECK(near(sony.afSize, 1073.0 * 808 / (7008.0 * 4672)) && sony.afMode.value == "Flexible Spot");
    const Photo fuji = af(R"({"Orientation":1,"FocusPixel":"3863 2575","ExifImageWidth":7728,"ExifImageHeight":5152,"ImageWidth":7728,"ImageHeight":5152})");
    CHECK(near(fuji.afX, 0.49987) && near(fuji.afY, 0.4998) && !fuji.afPortrait.value);
    CHECK(!af(R"({"Orientation":1,"FocusPixel":"3863 2575","ExifImageWidth":5152,"ExifImageHeight":7728})").afX.isKnown());  // turned by a program
    CHECK(near(af(R"({"AFPointSelected":"0.25 0.75 0.25 0.75"})").afY, 0.75));
    CHECK(near(af(R"({"AFPointSelected":"undef 0.25 0.75"})").afX, 0.25));
    CHECK(!af(R"({"AFPointSelected":"undef undef undef undef"})").afX.isKnown());
    const Photo nikon = af(R"({"Orientation":6,"AFAreaXPosition":1000,"AFAreaYPosition":1000,"AFImageWidth":8000,"AFImageHeight":5000})");
    CHECK(near(nikon.afX, 0.8) && near(nikon.afY, 0.125) && nikon.afPortrait.value);
    CHECK(!af(R"({"AFAreaXPosition":0,"AFAreaYPosition":0,"AFImageWidth":8000,"AFImageHeight":5000})").afX.isKnown());
    CHECK(!af(R"({"FocusLocation":"7008 4672 9999 2336"})").afX.isKnown());  // outside the frame
    return TEST_RESULT();
}

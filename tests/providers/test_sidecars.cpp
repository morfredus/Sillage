// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Sidecar readers on small invented files: XMP (darktable and generic), Lightcraft, DxO PhotoLab,
// matching to images, merging, and the three states of the resulting fields.
#include <string>
#include <vector>

#include "check.h"
#include "sillage/sidecars.h"

using namespace sillage;

namespace {

// A darktable sidecar, long form: lists in rdf:Seq / rdf:Bag, hashes that tell it was edited.
const char* kDarktable = R"(<?xml version="1.0" encoding="UTF-8"?>
<x:xmpmeta xmlns:x="adobe:ns:meta/">
 <rdf:RDF xmlns:rdf="http://www.w3.org/1999/02/22-rdf-syntax-ns#">
  <rdf:Description rdf:about="" xmlns:xmp="http://ns.adobe.com/xap/1.0/"
    xmlns:darktable="http://darktable.sf.net/" xmlns:lr="http://ns.adobe.com/lightroom/1.0/"
    xmlns:dc="http://purl.org/dc/elements/1.1/" xmp:Rating="3" darktable:xmp_version="5"
    darktable:history_basic_hash="aa" darktable:history_auto_hash="bb" darktable:history_current_hash="cc">
   <darktable:colorlabels><rdf:Seq><rdf:li>0</rdf:li><rdf:li>2</rdf:li></rdf:Seq></darktable:colorlabels>
   <lr:hierarchicalSubject><rdf:Bag><rdf:li>Nature|Birds</rdf:li><rdf:li>darktable|format|raw</rdf:li></rdf:Bag></lr:hierarchicalSubject>
   <dc:title><rdf:Alt><rdf:li xml:lang="x-default">Titre &amp; co &#233;</rdf:li></rdf:Alt></dc:title>
  </rdf:Description>
 </rdf:RDF>
</x:xmpmeta>)";

// Another software's XMP, short form (properties are attributes), with a prefix chosen freely
// ("xap" for the XMP namespace) and Lightcraft's flag.
const char* kGeneric = R"(<x:xmpmeta xmlns:x="adobe:ns:meta/"><rdf:RDF xmlns:rdf="http://www.w3.org/1999/02/22-rdf-syntax-ns#">
 <rdf:Description xmlns:xap="http://ns.adobe.com/xap/1.0/" xmlns:crs="http://ns.adobe.com/camera-raw-settings/1.0/"
   xmlns:lc="http://ns.lightcraft.app/lc/1.0/" xmlns:exif="http://ns.adobe.com/exif/1.0/"
   xap:Rating="-1" xap:Label="Green" crs:HasSettings="True" lc:flag="Pick"
   exif:GPSLatitude="48,51.5N" exif:GPSLongitude="2,21W"/>
</rdf:RDF></x:xmpmeta>)";

// DxO PhotoLab: nested tables.
const char* kDop = R"(Sidecar = {
  Source = { Items = { {
    Rating = 4,
    Keywords = { { "Places", "France" }, { "darktable", "format" }, "Solo" },
    GPSLatitude = 45.5, GPSLongitude = 6.25,
    IPTC = { statusCopyrightNotice = "(c) me" }
  } } }
})";

}  // namespace

int main() {
    // Developed: DxO or ART proves it; no sidecar of a developing program says false; an unchecked program says nothing.
    CHECK(developedState({"dxo"}) == std::optional<bool>(true));
    CHECK(developedState({"xmp", "art"}) == std::optional<bool>(true));
    CHECK(developedState({"darktable", "art"}) == std::optional<bool>(true));
    CHECK(developedState({}) == std::optional<bool>(false));
    CHECK(developedState({"xmp"}) == std::optional<bool>(false));
    CHECK(!developedState({"darktable"}));
    CHECK(!developedState({"rawtherapee", "xmp"}));
    CHECK(!developedState({std::string()}));  // a sidecar that could not be read

    // XMP, darktable
    const XmpDocument dt = parseXmp(kDarktable);
    CHECK(dt.ok);
    CHECK_EQ(dt.first("xmp:Rating"), std::string("3"));
    CHECK_EQ(dt.first("dc:title"), std::string("Titre & co \xC3\xA9"));  // entity and numeric reference
    const ProviderRead rd = readSidecarXmp(dt, 0);
    CHECK_EQ(rd.source, std::string("darktable"));
    CHECK(rd.rating && *rd.rating == 3);
    CHECK(rd.rejected && !*rd.rejected);         // darktable codes a rejection in the rating
    CHECK(rd.edited && *rd.edited);              // the current hash differs from basic and auto
    CHECK_EQ(rd.labels, static_cast<int>(LabelRed | LabelGreen));
    CHECK(rd.hasLabels && rd.hasKeywords);
    CHECK_EQ(rd.keywords.size(), 1u);            // darktable's own tag is not a keyword
    CHECK_EQ(rd.keywords[0], std::string("Nature | Birds"));
    CHECK(rd.title && *rd.title == "Titre & co \xC3\xA9");

    // XMP, generic, with Lightcraft
    const XmpDocument gx = parseXmp(kGeneric);
    CHECK(gx.ok);
    const ProviderRead rg = readSidecarXmp(gx, 0);
    CHECK_EQ(rg.source, std::string("xmp"));
    CHECK(rg.rejected && *rg.rejected);          // -1 is a rejection...
    CHECK(!rg.rating);                           // ...and says nothing about the stars
    CHECK_EQ(rg.labels, static_cast<int>(LabelGreen));
    CHECK(rg.edited && *rg.edited);              // crs:HasSettings
    CHECK(rg.latitude && rg.longitude);
    CHECK(rg.latitude && *rg.latitude > 48.85 && *rg.latitude < 48.86);
    CHECK(rg.longitude && *rg.longitude < -2.3 && *rg.longitude > -2.4);  // west is negative
    const ProviderRead lc = readSidecarLightcraft(gx, 0);
    CHECK_EQ(lc.source, std::string("lightcraft"));
    CHECK(lc.picked && *lc.picked);
    CHECK(lc.rejected && !*lc.rejected);
    CHECK(readSidecarLightcraft(dt, 0).source.empty());  // no lc:flag: nothing to say

    // Lightcraft, "edited" from lc:settings: a photo nobody touched carries every tool at its default value.
    const auto lcEdited = [](const std::string& tools, const std::string& flag = "none") {
        const std::string xml = "<x:xmpmeta xmlns:x=\"adobe:ns:meta/\"><rdf:RDF xmlns:rdf=\"http://www.w3.org/1999/02/22-rdf-syntax-ns#\">"
            "<rdf:Description xmlns:lc=\"http://ns.lightcraft.app/lc/1.0/\"><lc:settings>" + tools + "</lc:settings>" +
            (flag.empty() ? "" : "<lc:flag>" + flag + "</lc:flag>") + "</rdf:Description></rdf:RDF></x:xmpmeta>";
        return readSidecarLightcraft(parseXmp(xml), 0);
    };
    const std::string base = R"({"version":1,"treatment":"color","wb":{"mode":"asShot","temp":6500.0,"tint":0.0},)"
        R"("light":{"exposure":0.0,"contrast":0.0},"color":{"vibrance":0.0},"detail":{"sharpen_amount":0.0,"nr_color":0.0},)"
        R"("optics":{"remove_ca":false,"lens_profile":false,"distortion":0.0},)"
        R"("crop":{"geometry":{"rect":{"x0":0.0,"y0":0.0,"x1":1.0,"y1":1.0},"angle":0.0},"flip_h":false},"masks":[],"spots":[]})";
    const auto with = [&base](const std::string& from, const std::string& to) {
        std::string t = base;
        const std::size_t at = t.find(from);
        CHECK(at != std::string::npos);
        return t.replace(at, from.size(), to);
    };
    const ProviderRead untouched = lcEdited(base);
    CHECK_EQ(untouched.source, std::string("lightcraft"));
    CHECK(untouched.edited && !*untouched.edited);
    CHECK(untouched.picked && !*untouched.picked);
    // What the program fills in by itself does not count: the white balance read from the file, the sharpening per camera.
    CHECK(lcEdited(with(R"("temp":6500.0)", R"("temp":5033.0)")).edited == std::optional<bool>(false));
    CHECK(lcEdited(with(R"("sharpen_amount":0.0)", R"("sharpen_amount":40.0)")).edited == std::optional<bool>(false));
    CHECK(lcEdited(with(R"("lens_profile":false)", R"("lens_profile":true)")).edited == std::optional<bool>(false));
    // What a person sets does.
    CHECK(lcEdited(with(R"("exposure":0.0)", R"("exposure":-0.27)")).edited == std::optional<bool>(true));
    CHECK(lcEdited(with(R"("vibrance":0.0)", R"("vibrance":30.0)")).edited == std::optional<bool>(true));
    CHECK(lcEdited(with(R"("x0":0.0)", R"("x0":0.1)")).edited == std::optional<bool>(true));   // a crop
    CHECK(lcEdited(with(R"("x1":1.0)", R"("x1":0.8)")).edited == std::optional<bool>(true));
    CHECK(lcEdited(with(R"("flip_h":false)", R"("flip_h":true)")).edited == std::optional<bool>(true));
    CHECK(lcEdited(with(R"("remove_ca":false)", R"("remove_ca":true)")).edited == std::optional<bool>(true));
    CHECK(lcEdited(with(R"("mode":"asShot")", R"("mode":"custom")")).edited == std::optional<bool>(true));
    CHECK(lcEdited(with(R"("treatment":"color")", R"("treatment":"bw")")).edited == std::optional<bool>(true));
    CHECK(lcEdited(with(R"("masks":[])", R"("masks":[{"kind":"radial"}])")).edited == std::optional<bool>(true));
    // A tool the reader does not know cannot make a photo look edited, and a document it does not know says nothing.
    CHECK(lcEdited(with(R"("version":1,)", R"("version":1,"newTool":{"amount":5.0},)")).edited == std::optional<bool>(false));
    CHECK(!lcEdited("not json").edited);
    CHECK(!lcEdited(R"({"hello":"world"})").edited);
    // The flag is still read, and the settings alone are enough to credit the provider.
    const ProviderRead flagged = lcEdited(with(R"("exposure":0.0)", R"("exposure":1.0)"), "reject");
    CHECK(flagged.rejected && *flagged.rejected && flagged.edited && *flagged.edited);
    const ProviderRead noFlag = lcEdited(base, "");
    CHECK_EQ(noFlag.source, std::string("lightcraft"));
    CHECK(!noFlag.picked && !noFlag.rejected);

    // What is not XMP, and damaged files
    CHECK(!parseXmp("").ok);
    CHECK(!parseXmp("not xml at all").ok);
    CHECK(!parseXmp("<a><b></a>").ok);                    // mismatched tags before any Description
    const std::string cut = std::string(kDarktable).substr(0, std::string(kDarktable).find("</rdf:Description>"));
    const XmpDocument truncated = parseXmp(cut);          // cut inside the document: what was read is kept
    CHECK(truncated.ok);
    CHECK_EQ(truncated.first("xmp:Rating"), std::string("3"));
    CHECK(!parseXmp("<x:xmpmeta xmlns:x=\"adobe:ns:meta/\"><rdf:RDF xmlns:rdf=\"http://www.w3.org/1999/02/22-rdf-syntax-ns#\">"
                    "<rdf:Description xmp:Rating=\"3\"/></rdf:RDF></x:xmpmeta>").ok);  // undeclared prefix stops the read
    // An empty keyword bag is a known empty list, not an unknown one.
    const XmpDocument empty = parseXmp(R"(<r:RDF xmlns:r="http://www.w3.org/1999/02/22-rdf-syntax-ns#"
        xmlns:lr="http://ns.adobe.com/lightroom/1.0/"><r:Description><lr:hierarchicalSubject><r:Bag/></lr:hierarchicalSubject></r:Description></r:RDF>)");
    CHECK(empty.ok && empty.has("lr:hierarchicalSubject"));
    CHECK(readSidecarXmp(empty, 0).hasKeywords);
    CHECK(readSidecarXmp(empty, 0).keywords.empty());
    // Latin-1 declared in the prolog.
    const XmpDocument latin = parseXmp(std::string("<?xml version=\"1.0\" encoding=\"ISO-8859-1\"?><r:RDF xmlns:r=\"http://www.w3.org/1999/02/22-rdf-syntax-ns#\" "
        "xmlns:dc=\"http://purl.org/dc/elements/1.1/\"><r:Description dc:title=\"caf\xE9\"/></r:RDF>"));
    CHECK_EQ(latin.first("dc:title"), std::string("caf\xC3\xA9"));

    // DxO PhotoLab
    const ProviderRead dx = readSidecarDop(kDop, 0);
    CHECK_EQ(dx.source, std::string("dxo"));
    CHECK(dx.rating && *dx.rating == 4);
    CHECK_EQ(dx.keywords.size(), 2u);                     // darktable's imported tag is dropped
    CHECK_EQ(dx.keywords[0], std::string("Places | France"));
    CHECK_EQ(dx.keywords[1], std::string("Solo"));
    CHECK(dx.latitude && *dx.latitude == 45.5 && dx.longitude && *dx.longitude == 6.25);
    CHECK(dx.rights && *dx.rights == "(c) me");
    CHECK(!dx.edited);                                    // no Settings table in this sample: unknown
    // "Edited" is the content of Settings.Overrides (what differs from the applied preset), invented samples of the real shape.
    const auto dopWith = [](const std::string& settings) {
        return readSidecarDop("Sidecar = { Source = { Items = { { Rating = 2, Settings = { " + settings + " } } } } }", 0);
    };
    const ProviderRead untouchedDop = dopWith("Base = { ExposureActive = false, CropAuto = true, }, Overrides = { }");
    CHECK(untouchedDop.edited && !*untouchedDop.edited);
    const ProviderRead editedDop = dopWith("Base = { ExposureActive = false, }, Overrides = { HazeRemovalActive = false, LightingV3Intensity = 25, }");
    CHECK(editedDop.edited && *editedDop.edited);
    CHECK(!dopWith("Base = { ExposureActive = false, }").edited);                 // no Overrides table: unknown
    CHECK(dopWith("Overrides = { }").rating == std::optional<int>(2));
    CHECK(!readSidecarDop("Sidecar = { Source = { Items = { { Rating = 0 } } } }", 0).rating);   // 0 = "not rated": says nothing
    CHECK(!readSidecarDop("Sidecar = { Source = { Items = { { Rating = 2 } } } }", 0).edited);
    CHECK(readSidecarDop("garbage", 0).source.empty());
    CHECK(readSidecarDop("Sidecar = { Source = { Items = { { Rating = 9 } } } }", 0).rating == std::nullopt);

    // RawTherapee: a synthetic profile, with the sections of the real format.
    const std::string pp3 =
        "[Version]\nAppVersion=5.9\nVersion=346\n\n[General]\nRank=4\nColorLabel=3\nInTrash=false\n\n[Exposure]\nAuto=false\n\n"
        "[IPTC]\nKeywords=Places;Solo;a\\;b;\n";
    const ProviderRead rt = readSidecarRawTherapee(pp3, 0);
    CHECK_EQ(rt.source, std::string("rawtherapee"));
    CHECK(rt.rating && *rt.rating == 4);
    CHECK(rt.hasLabels && rt.labels == LabelGreen);
    CHECK(rt.rejected && !*rt.rejected);
    CHECK(rt.hasKeywords && rt.keywords.size() == 3u && rt.keywords[0] == "Places" && rt.keywords[2] == "a;b");   // `\;` is a semicolon
    CHECK(!rt.edited);                                     // never claimed: a profile exists as soon as an image is opened
    // The defaults say nothing about the stars: 0 is "not ranked", and an empty keyword list is not a statement.
    const ProviderRead rtDefault = readSidecarRawTherapee("[General]\r\nRank=0\r\nColorLabel=0\r\nInTrash=false\r\n\r\n[IPTC]\r\nKeywords=\r\n", 0);
    CHECK_EQ(rtDefault.source, std::string("rawtherapee"));
    CHECK(!rtDefault.rating && rtDefault.hasLabels && rtDefault.labels == 0 && !rtDefault.hasKeywords);
    CHECK(readSidecarRawTherapee("[General]\nInTrash=true\nColorLabel=5\nRank=9\n", 0).rejected == std::optional<bool>(true));
    CHECK(readSidecarRawTherapee("[General]\nColorLabel=5\nRank=9\n", 0).labels == LabelPurple);
    CHECK(!readSidecarRawTherapee("[General]\nRank=9\nColorLabel=7\n", 0).rating);          // out of range: nothing guessed
    CHECK(!readSidecarRawTherapee("[General]\nColorLabel=7\n", 0).hasLabels);
    CHECK(readSidecarRawTherapee("just some text\n", 0).source.empty());                     // not an INI file: no provider
    CHECK(readSidecarRawTherapee("[Version]\nAppVersion=5.9\n", 0).source == "rawtherapee");  // readable, nothing known
    {
        // ART writes the same INI as RawTherapee (invented file, same structure as a real one): the color label and the trash flag
        // are read, with the source told apart; ART keeps no stars, and "edited" is never claimed.
        const ProviderRead art = readSidecarArt("[Version]\nAppVersion=1.26.12\nVersion=1047\n\n[General]\nColorLabel=3\nInTrash=true\n\n[Exposure]\nEnabled=true\nCompensation=0\n", 0);
        CHECK_EQ(art.source, std::string("art"));
        CHECK(art.hasLabels && art.labels == (1 << 2));  // 3 is green: the third bit
        CHECK(art.rejected && *art.rejected);
        CHECK(!art.rating && !art.edited);
        CHECK(readSidecarArt("just some text\n", 0).source.empty());  // not an INI file: no provider
        const ProviderRead plain = readSidecarArt("[General]\nColorLabel=0\nInTrash=false\n", 0);
        CHECK(plain.hasLabels && plain.labels == 0 && plain.rejected && !*plain.rejected);  // "none" and "not in the trash" are answers
        // The profile belongs to the image by its full name, next to the other sidecars, and is read when ART is switched on.
        const auto af = [](const char* name) { return SidecarFile{"/d", name, 10, 20}; };
        const std::vector<SidecarRef> arpRefs = matchSidecars("IMG_4.DNG", "/d", {af("IMG_4.DNG.arp"), af("IMG_4.arp"), af("IMG_5.DNG.arp")}, {"img_4.dng"});
        CHECK_EQ(arpRefs.size(), 1u);
        CHECK_EQ(arpRefs[0].name, std::string("IMG_4.DNG.arp"));
        const SidecarReader arpReader = [](const SidecarRef&) -> std::optional<std::string> { return std::string("[General]\nColorLabel=2\nInTrash=false\n"); };
        const LibraryResult withArt = readLibrary(arpRefs, {"art"}, arpReader);
        CHECK(!withArt.versions.empty() && withArt.versions[0].labels == (1 << 1));
        const LibraryResult noArt = readLibrary(arpRefs, {"xmp"}, arpReader);
        CHECK(noArt.versions.empty() || noArt.versions[0].labels != (1 << 1));  // a reader that is off does not exist for the pass
    }
    {
        // The profile belongs to the image by its full name, and it is merged with the others field by field.
        const auto sf = [](const char* name) { return SidecarFile{"/d", name, 10, 20}; };
        const std::vector<SidecarFile> rtFolder = {sf("IMG_9.RAF.pp3"), sf("IMG_9.pp3"), sf("IMG_9.RAF.xmp")};
        const std::vector<SidecarRef> rtRefs = matchSidecars("IMG_9.RAF", "/d", rtFolder, {"img_9.raf"});
        CHECK_EQ(rtRefs.size(), 2u);
        CHECK_EQ(rtRefs[0].name, std::string("IMG_9.RAF.xmp"));
        CHECK_EQ(rtRefs[1].name, std::string("IMG_9.RAF.pp3"));
        const SidecarReader reader = [&](const SidecarRef& ref) -> std::optional<std::string> {
            if (ref.name == "IMG_9.RAF.pp3") return std::string("[General]\nRank=0\nColorLabel=0\nInTrash=true\n");
            return std::string("<x:xmpmeta xmlns:x=\"adobe:ns:meta/\"><rdf:RDF xmlns:rdf=\"http://www.w3.org/1999/02/22-rdf-syntax-ns#\">"
                               "<rdf:Description xmlns:xmp=\"http://ns.adobe.com/xap/1.0/\" xmp:Rating=\"2\"/></rdf:RDF></x:xmpmeta>");
        };
        const LibraryResult merged = readLibrary(rtRefs, {"rawtherapee", "xmp"}, reader);
        CHECK(!merged.versions.empty());
        CHECK(merged.versions[0].rating && *merged.versions[0].rating == 2);   // the profile's 0 does not override the XMP's 2
        CHECK(merged.versions[0].rejected && *merged.versions[0].rejected);    // but its trash flag is a rejection
        // A provider that is not switched on does not exist for the pass.
        const LibraryResult without = readLibrary(rtRefs, {"xmp"}, reader);
        CHECK(without.versions[0].rejected == std::nullopt || !*without.versions[0].rejected);
    }

    // Which sidecar belongs to which image
    const auto file = [](const char* name) { return SidecarFile{"/d", name, 10, 20}; };
    const std::vector<SidecarFile> folder = {file("IMG_1.ARW.xmp"), file("img_1.xmp"), file("IMG_1_02.ARW.xmp"),
        file("IMG_1.ARW.dop"), file("IMG_5_01.ARW.xmp"), file("note.txt")};
    const std::set<std::string> images = {"img_1.arw", "img_1.jpg", "img_5.arw", "img_5_01.arw"};
    const std::vector<SidecarRef> m1 = matchSidecars("IMG_1.ARW", "/d", folder, images);
    CHECK_EQ(m1.size(), 3u);                              // IMG_1.ARW.xmp (not img_1.xmp), the DxO file, the copy 2
    CHECK_EQ(m1[0].name, std::string("IMG_1.ARW.xmp"));
    CHECK_EQ(m1[0].version, 0);
    CHECK_EQ(m1[1].name, std::string("IMG_1.ARW.dop"));
    CHECK_EQ(m1[2].version, 2);
    CHECK_EQ(m1[2].path, std::string("/d/IMG_1_02.ARW.xmp"));
    const std::vector<SidecarRef> jpg = matchSidecars("IMG_1.JPG", "/d", folder, images);
    CHECK_EQ(jpg.size(), 1u);                             // the shared IMG_1.xmp
    CHECK_EQ(jpg[0].name, std::string("img_1.xmp"));
    CHECK_EQ(matchSidecars("IMG_5.ARW", "/d", folder, images).size(), 0u);   // IMG_5_01.ARW is an image: its sidecar is its own
    CHECK_EQ(matchSidecars("IMG_5_01.ARW", "/d", folder, images).size(), 1u);

    // Merging
    ProviderRead a, b;
    a.source = "darktable"; a.rating = 2; a.rejected = false; a.edited = false; a.hasKeywords = true; a.keywords = {"x"};
    b.source = "dxo"; b.rating = 5; b.rejected = true; b.edited = true;
    const LibraryResult merged = mergeReads({b, a}, {"darktable", "dxo"});
    CHECK_EQ(merged.versions.size(), 1u);
    const LibraryVersion& v = merged.versions[0];
    CHECK(v.rating && *v.rating == 2);                   // the best ranked provider gives the rating
    CHECK_EQ(v.sources.at("rating"), std::string("darktable"));
    CHECK(v.rejected && *v.rejected);                    // one "rejected" wins
    CHECK_EQ(v.sources.at("rejected"), std::string("dxo"));
    CHECK(v.edited && *v.edited);                        // one "edited" wins
    CHECK_EQ(merged.mainSource, std::string("darktable"));
    CHECK_EQ(mergeReads({a}, {"dxo"}).mainSource, std::string("darktable"));   // not listed: ranked after the others, still the main one

    // Two sidecars that state the same field: the most recently written wins, a preferred provider wins instead.
    ProviderRead older, newer, embedded;
    older.source = "xmp"; older.written = 100; older.rating = 2; older.picked = true;
    newer.source = "dxo"; newer.written = 200; newer.rating = 4;
    embedded.source = "file"; embedded.written = 999; embedded.rating = 1;       // the image's own XMP is always last, whatever its date
    const std::vector<std::string> order = {"darktable", "xmp", "dxo"};
    const LibraryResult byDateResult = mergeReads({older, newer, embedded}, order);
    const LibraryVersion& byDate = byDateResult.versions[0];
    CHECK(byDate.rating && *byDate.rating == 4);
    CHECK_EQ(byDate.sources.at("rating"), std::string("dxo"));
    CHECK(byDate.picked && *byDate.picked);              // only the older one states it: it still counts
    CHECK_EQ(byDate.sources.at("picked"), std::string("xmp"));
    CHECK(mergeReads({older, newer, embedded}, order, "xmp").versions[0].rating == std::optional<int>(2));    // the preferred one wins
    CHECK(mergeReads({older, newer, embedded}, order, "dxo").versions[0].rating == std::optional<int>(4));
    CHECK(mergeReads({older, newer, embedded}, order, "darktable").versions[0].rating == std::optional<int>(4));  // not there: the rule is moot
    older.written = newer.written = 100;
    CHECK(mergeReads({newer, older}, order).versions[0].rating == std::optional<int>(2));                    // same date: the priority settles it
    older.written = newer.written = 0;
    CHECK(mergeReads({newer, older}, order).versions[0].rating == std::optional<int>(2));                    // no date known: the same
    older.written = 300;
    CHECK(mergeReads({older, newer}, order, "dxo").versions[0].rating == std::optional<int>(4));            // preferred beats a newer file

    // A whole image, the three states, and an unreadable sidecar
    const SidecarReader reader = [](const SidecarRef& r) -> std::optional<std::string> {
        if (r.name == "IMG_1.ARW.xmp") return std::string(kDarktable);
        if (r.name == "IMG_1.ARW.dop") return std::string("\x01\x02 not a dop");
        return std::nullopt;                              // IMG_1_02.ARW.xmp cannot be opened
    };
    const LibraryResult lib = readLibrary(m1, {"darktable", "xmp", "dxo", "lightcraft"}, reader);
    CHECK_EQ(lib.sidecars.size(), 3u);
    CHECK(lib.sidecars[0].readable && lib.sidecars[0].source == "darktable");
    CHECK(!lib.sidecars[1].readable);                     // not a .dop
    CHECK(!lib.sidecars[2].readable);                     // cannot be opened
    Photo withUnreadable;
    applyLibrary(withUnreadable, lib);
    CHECK(withUnreadable.rating.isKnown() && withUnreadable.rating.value == 3);
    CHECK(withUnreadable.picked.state == State::Unusable);    // nobody says it, and a sidecar could not be read
    CHECK(withUnreadable.versions.isKnown() && withUnreadable.versions.value == 1);
    CHECK(withUnreadable.keywords.isKnown() && withUnreadable.keywords.value.size() == 1);

    const std::vector<SidecarRef> only = {m1[0]};
    Photo clean;
    applyLibrary(clean, readLibrary(only, {"darktable", "xmp", "dxo", "lightcraft"}, reader));
    CHECK(clean.picked.state == State::Absent);           // same field, nothing unreadable: simply not said
    CHECK(clean.editedAny.isKnown() && clean.editedAny.value);
    CHECK(clean.colorLabels.isKnown() && clean.colorLabels.value.size() == 2);
    // The dates travel from the files: a darktable .xmp written before a .dop loses to it, unless darktable is the preferred one.
    {
        std::vector<SidecarRef> two(2);
        two[0].name = "IMG_1.ARW.xmp"; two[0].mtime = 100;
        two[1].name = "IMG_1.ARW.dop"; two[1].mtime = 200;
        const SidecarReader both = [](const SidecarRef& r) -> std::optional<std::string> {
            return r.name == "IMG_1.ARW.xmp" ? std::string(kDarktable) : std::string(kDop);
        };
        const std::vector<std::string> active = {"darktable", "xmp", "dxo"};
        CHECK(readLibrary(two, active, both).versions[0].rating == std::optional<int>(4));                  // the .dop is newer
        CHECK(readLibrary(two, active, both, nullptr, "darktable").versions[0].rating == std::optional<int>(3));
        two[0].mtime = 300;
        CHECK(readLibrary(two, active, both).versions[0].rating == std::optional<int>(3));                  // now the .xmp is
    }
    // Only the "xmp" provider active: a darktable file is still read, as generic XMP.
    const LibraryResult asXmp = readLibrary(only, {"xmp"}, reader);
    CHECK_EQ(asXmp.mainSource, std::string("xmp"));
    // No provider active: the sidecar does not exist for us.
    Photo nothing;
    applyLibrary(nothing, readLibrary(only, {"dxo"}, reader));
    CHECK(nothing.versions.isKnown() && nothing.versions.value == 0);
    CHECK(nothing.source.state == State::Absent);
    // The image's own position wins over a sidecar's.
    Photo located;
    located.latitude = Value<double>::known(10.0);
    located.longitude = Value<double>::known(20.0);
    applyLibrary(located, readLibrary({}, {"xmp"}, reader, nullptr));
    CHECK(located.latitude.value == 10.0 && located.gpsSource.isKnown() && located.gpsSource.value == "file");
    return TEST_RESULT();
}

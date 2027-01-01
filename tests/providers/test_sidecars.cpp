// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Sidecar readers on small invented files: XMP (darktable and generic), Lightcraft, DxO PhotoLab,
// matching to images, merging, and the three states of the resulting fields.
#include <cmath>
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
    CHECK(readSidecarDop("Sidecar = { Source = { Items = { { IPTC = { contentDescription = [[DCIM\\100MEDIA\\a.JPG]], }, Rating = 4 } } } }", 0).rating == 4);
    CHECK(readSidecarDop("Sidecar = { Source = { Items = { { Name = [[never closed", 0).source.empty());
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
    // Edited follows the order of trust like the rating (darktable first here), but every program that says yes is named.
    CHECK(v.edited && !*v.edited);
    CHECK_EQ(v.sources.at("edited"), std::string("darktable"));
    CHECK_EQ(v.editedIn.size(), 1u);
    CHECK_EQ(v.editedIn[0], std::string("dxo"));
    // Developed: darktable's library says yes, the order of trust has darktable first, and the library is named "darktable".
    ProviderRead dtLib;
    dtLib.source = "darktable-db"; dtLib.developed = true; dtLib.edited = true;
    const LibraryResult dtMerged = mergeReads({b, dtLib}, {"darktable-db", "dxo"});
    CHECK(dtMerged.versions[0].developed && *dtMerged.versions[0].developed);
    CHECK_EQ(dtMerged.versions[0].developedIn.size(), 1u);
    CHECK_EQ(dtMerged.versions[0].developedIn[0], std::string("darktable"));
    CHECK_EQ(dtMerged.versions[0].editedIn.size(), 2u);        // both programs touched it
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

    // The crop, read on real files (the same shot cropped in several programs, 2026-12-17): the share of the frame each one keeps.
    {
        const auto near = [](std::optional<double> got, double expected) { return got && std::fabs(*got - expected) < 0.0005; };
        // ART (and RawTherapee, same keys): pixels of the processed frame, so the size of the frame is needed.
        const ProviderRead art = readSidecarArt("[General]\nRank=0\n[Crop]\nEnabled=true\nX=821\nY=1244\nW=3183\nH=3183\nFixedRatio=true\nRatio=1:1\n", 0);
        CHECK(art.crop && art.crop->pixels && !art.crop->isNone());
        CHECK(!cropShare(*art.crop));                                       // the frame is not known
        CHECK(near(cropShare(*art.crop, 6012, 4016), 0.4197));              // ART's own frame for this raw
        CHECK(near(cropShare(*art.crop, 6000, 4000), 0.4222));              // DefaultCropSize: under 1% off
        CHECK(std::fabs(cropZoom(*cropShare(*art.crop, 6012, 4016)) - 1.5436) < 0.001);
        const ProviderRead artJpg = readSidecarArt("[Crop]\nEnabled=true\nX=0\nY=1715\nW=4000\nH=2250\nRatio=16:9\n", 0);
        CHECK(near(cropShare(*artJpg.crop, 4000, 6000), 0.375));            // 16:9 cut out of a portrait 3:2: the frame turns, the product does not
        // A switched-off crop keeps the whole frame, whatever numbers it still holds; a crop with no numbers says nothing.
        const ProviderRead off = readSidecarRawTherapee("[Crop]\nEnabled=false\nX=-1\nY=-1\nW=4609\nH=3457\n", 0);
        CHECK(off.crop && off.crop->isNone() && near(cropShare(*off.crop), 1.0));
        CHECK(!readSidecarArt("[Crop]\nEnabled=true\n", 0).crop);
        CHECK(!readSidecarArt("[General]\nRank=1\n", 0).crop);              // no crop section: unknown
        // On and the whole frame (seen on a real .pp3: 6240 x 4160 on a 6240 x 4160 raw): a share of 1, not a crop.
        const ProviderRead whole = readSidecarRawTherapee("[Crop]\nEnabled=true\nX=0\nY=0\nW=6240\nH=4160\n", 0);
        CHECK(near(cropShare(*whole.crop, 6240, 4160), 1.0));
        CHECK(near(cropShare(*whole.crop, 6000, 4000), 1.0));               // larger than the frame it is told: kept to 1

        // darktable: `crop` step of the history, floats (left, top, RIGHT, BOTTOM). The raw holds two steps, the last one counts.
        const auto dtXmp = [](int historyEnd, const char* params12, const char* enabled12) {
            return std::string(R"(<x:xmpmeta xmlns:x="adobe:ns:meta/"><rdf:RDF xmlns:rdf="http://www.w3.org/1999/02/22-rdf-syntax-ns#">
 <rdf:Description rdf:about="" xmlns:darktable="http://darktable.sf.net/" darktable:xmp_version="5" darktable:history_end=")") +
                   std::to_string(historyEnd) + R"(">
  <darktable:history><rdf:Seq>
   <rdf:li darktable:num="9" darktable:operation="flip" darktable:enabled="1" darktable:params="ffffffff"/>
   <rdf:li darktable:num="11" darktable:operation="crop" darktable:enabled="1" darktable:params="a00c7d3d90cb9b3dd8f35e3fa871653f0000000000000000"/>
   <rdf:li darktable:num="12" darktable:operation="crop" darktable:enabled=")" + enabled12 + R"(" darktable:params=")" + params12 + R"("/>
  </rdf:Seq></darktable:history>
 </rdf:Description></rdf:RDF></x:xmpmeta>)";
        };
        const char* second = "a00c7d3d91cb9b3dd8f35e3fa971653f0000000000000000";
        const ProviderRead dtRaw = readSidecarXmp(parseXmp(dtXmp(13, second, "1")), 0);
        CHECK(dtRaw.crop && !dtRaw.crop->pixels && near(cropShare(*dtRaw.crop), 0.6636));   // (0.871 - 0.062) x (0.896 - 0.076)
        CHECK(near(cropShare(*dtRaw.crop), 0.6636) && std::fabs(cropZoom(*cropShare(*dtRaw.crop)) - 1.2276) < 0.001);
        CHECK(near(cropShare(*readSidecarXmp(parseXmp(dtXmp(12, second, "1")), 0).crop), 0.6636));   // history_end cuts step 12 off: step 11 counts, same crop
        CHECK(readSidecarXmp(parseXmp(dtXmp(13, second, "0")), 0).crop->isNone());              // the last crop step is switched off
        CHECK(readSidecarXmp(parseXmp(dtXmp(11, second, "1")), 0).crop->isNone());              // steps 11 and 12 are beyond history_end: no crop applied
        CHECK(!readSidecarXmp(parseXmp(dtXmp(13, "gz48eJxjZBgFowABWAbaAaNgwAEANOwADw==", "1")), 0).crop);   // compressed block: not read, unknown
        CHECK(!readSidecarXmp(parseXmp(dtXmp(13, "f211a83e", "1")), 0).crop);                   // too short: unknown
        CHECK(!readSidecarXmp(parseXmp(dtXmp(13, "zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz", "1")), 0).crop);   // not hexadecimal
        const ProviderRead dtJpg = readSidecarXmp(parseXmp(dtXmp(5, "f211a83e00000000ba61643f0000803f0000000000000000", "1")), 0);
        CHECK(dtJpg.crop && near(cropShare(*dtJpg.crop), 1.0));                              // steps 11 and 12 are past history_end 5: none applied
        // A darktable file with no history says nothing about the crop; a short form without any `crop` step is a known "no crop".
        CHECK(!readSidecarXmp(parseXmp(kDarktable), 0).crop);

        // DxO: `CropRect = { x, y, w, h }` under Overrides (the preset's, under Base, is the whole frame).
        const auto dxo = [](const char* overrides) {
            return std::string("Sidecar = { Source = { Items = { { Settings = { Base = { CropActive = true, CropAuto = true, CropRect = { 0, 0, 1, 1, } }, "
                               "Overrides = { ") + overrides + " }, Version = \"19.8\" } } } } }";
        };
        const ProviderRead dxoRaw = readSidecarDop(dxo("CropRatio = 1, CropAuto = false, CropRect = { 0.31917577981948853, 0, 0.66500413417816162, 1, }"), 0);
        CHECK(dxoRaw.crop && near(cropShare(*dxoRaw.crop), 0.6650));
        CHECK(near(cropShare(*readSidecarDop(dxo("CropRatio = 1.29411769, CropAuto = false, CropRect = { 0, 0, 0.86059361696243286, 1, }"), 0).crop), 0.8606));
        CHECK(readSidecarDop(dxo("Exposure = 1"), 0).crop->isNone());               // nothing in Overrides: the preset's crop, the whole frame
        CHECK(readSidecarDop(dxo("CropActive = false"), 0).crop->isNone());         // switched off by the person
        CHECK(!readSidecarDop(dxo("CropRect = { 0.5, 0, 0.9, 1, }"), 0).crop);     // x + w beyond the frame: not trusted
        CHECK(!readSidecarDop("Sidecar = { Source = { Items = { { Rating = 3 } } } }", 0).crop);   // no Settings table: unknown

        // Lightcraft: `crop.geometry.rect`, the four edges (the noise of 1e-16 for 0 is snapped).
        const auto lcXmp = [](const char* rect) {
            return parseXmp(std::string(R"(<x:xmpmeta xmlns:x="adobe:ns:meta/"><rdf:RDF xmlns:rdf="http://www.w3.org/1999/02/22-rdf-syntax-ns#">
 <rdf:Description rdf:about="" xmlns:lc="http://ns.lightcraft.app/lc/1.0/"><lc:settings>{"light":{},"crop":{"geometry":{"rect":)") + rect +
                            R"(,"angle":0.0},"aspect":[500,400]}}</lc:settings></rdf:Description></rdf:RDF></x:xmpmeta>)");
        };
        const ProviderRead lcRaw = readSidecarLightcraft(lcXmp(R"({"x0":1.8e-16,"y0":5.1e-16,"x1":0.6606159833453386,"y1":0.7927391800144067})"), 0);
        CHECK(lcRaw.source == "lightcraft" && lcRaw.crop && near(cropShare(*lcRaw.crop), 0.5237));
        CHECK(near(cropShare(*readSidecarLightcraft(lcXmp(R"({"x0":0.2895186398642281,"y0":0.2474223678370738,"x1":0.9166666666666666,"y1":1.0})"), 0).crop), 0.4720));
        CHECK(readSidecarLightcraft(lcXmp(R"({"x0":0.0,"y0":0.0,"x1":1.0,"y1":1.0})"), 0).crop->isNone());
        CHECK(!readSidecarLightcraft(lcXmp(R"({"x0":0.6,"y0":0.0,"x1":0.2,"y1":1.0})"), 0).crop);   // an empty frame: unknown

        // Merging: a real crop wins over a "no crop", even from an cropOld sidecar (ART writes a sidecar on opening, crop off).
        ProviderRead cropNew, cropOld;
        cropNew.source = "art"; cropNew.written = 200; cropNew.crop = CropKept{};
        cropOld.source = "darktable"; cropOld.written = 100; cropOld.crop = CropKept{false, 0.8, 0.8};
        const LibraryResult cropMerged = mergeReads({cropNew, cropOld}, {"art", "darktable"}, "");
        CHECK(cropMerged.versions[0].crop && !cropMerged.versions[0].crop->isNone() && cropMerged.versions[0].sources.at("crop") == "darktable");
        // Two real crops: the most recent one. Only "no crop" and nothing else: no crop. Nothing: unknown.
        cropOld.written = 300;
        CHECK(mergeReads({cropNew, cropOld}, {"art", "darktable"}, "").versions[0].sources.at("crop") == "darktable");
        cropNew.crop = CropKept{true, 100, 100};
        cropNew.written = 400;
        CHECK(mergeReads({cropNew, cropOld}, {"art", "darktable"}, "").versions[0].sources.at("crop") == "art");
        ProviderRead none = cropNew;
        none.crop.reset();
        CHECK(!mergeReads({none}, {"art"}, "").versions[0].crop);
    }
    return TEST_RESULT();
}

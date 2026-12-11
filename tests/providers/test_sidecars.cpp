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
    CHECK(!dx.edited);                                    // never claimed: PhotoLab writes a .dop on opening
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

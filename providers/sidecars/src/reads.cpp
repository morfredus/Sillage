// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Turning an XMP document into what a provider knows (darktable, generic XMP, Lightcraft).
#include <string>
#include <vector>

#include "internal.h"
#include "sillage/sidecars.h"
#include "sillage/text.h"

namespace sillage {

using detail::cleaned;
using detail::isDarktableInternalKeyword;
using detail::nonEmpty;

namespace {

// XMP position: "48,51.123N", "48,51,7N" or a plain decimal.
std::optional<double> parseGps(const std::string& raw) {
    std::string s = text::trim(raw);
    if (s.empty()) return std::nullopt;
    int sign = 1;
    const char last = s.back();
    if (last == 'N' || last == 'E' || last == 'S' || last == 'W' || last == 'n' || last == 'e' || last == 's' || last == 'w') {
        if (last == 'S' || last == 's' || last == 'W' || last == 'w') sign = -1;
        s.pop_back();
    }
    double value = 0;
    double divisor = 1;
    for (const std::string& part : text::split(s, ',')) {
        const std::optional<double> n = text::toDouble(part);
        if (!n) return std::nullopt;
        value += *n / divisor;
        divisor *= 60;
    }
    return sign * value;
}

}  // namespace

ProviderRead readSidecarXmp(const XmpDocument& doc, int version) {
    ProviderRead r;
    r.version = version;
    if (!doc.ok) return r;
    const bool dt = doc.has("darktable:xmp_version");
    r.source = dt ? "darktable" : "xmp";

    // Rating: -1 is "rejected" (darktable and XMP convention). A rejection says nothing about the stars.
    if (const std::optional<int> rating = text::toInt(doc.first("xmp:Rating"))) {
        if (*rating < 0) {
            r.rejected = true;
        } else if (*rating <= 5) {
            r.rating = *rating;
            if (dt) r.rejected = false;  // darktable codes a rejection in the rating: 0..5 means not rejected
        }
    }

    // Color labels: darktable:colorlabels (0..4) and/or xmp:Label (a name).
    r.hasLabels = dt || doc.has("darktable:colorlabels") || doc.has("xmp:Label");
    if (const auto it = doc.props.find("darktable:colorlabels"); it != doc.props.end()) {
        for (const std::string& v : it->second) {
            const std::optional<int> n = text::toInt(v);
            if (n && *n >= 0 && *n <= 4) r.labels |= (1 << *n);
        }
    }
    r.labels |= labelMaskFromName(doc.first("xmp:Label"));

    // Keywords: hierarchical first, then digiKam, then the flat list.
    std::vector<std::string> keywords;
    const auto gather = [&](const char* key, char separator) {
        for (const std::string& v : doc.props.at(key)) keywords.push_back(normalizeKeyword(v, separator));
        r.hasKeywords = true;
    };
    if (doc.has("lr:hierarchicalSubject")) gather("lr:hierarchicalSubject", '|');
    else if (doc.has("digiKam:TagsList")) gather("digiKam:TagsList", '/');
    else if (doc.has("dc:subject")) gather("dc:subject", '|');
    // A darktable sidecar is authoritative on its keywords, even when empty: a keyword removed there
    // must not come back from the image.
    if (dt) r.hasKeywords = true;
    for (const std::string& k : cleaned(keywords))
        if (!isDarktableInternalKeyword(k)) r.keywords.push_back(k);

    r.title = nonEmpty(doc.first("dc:title"));
    r.description = nonEmpty(doc.first("dc:description"));
    if (const auto it = doc.props.find("dc:creator"); it != doc.props.end()) {
        std::string joined;
        for (const std::string& c : cleaned(it->second)) joined += (joined.empty() ? "" : ", ") + c;
        r.creator = nonEmpty(joined);
    }
    r.rights = nonEmpty(doc.first("dc:rights"));
    r.name = nonEmpty(doc.first("darktable:version_name"));

    // Edited?
    if (dt) {
        const std::string current = doc.first("darktable:history_current_hash");
        if (!current.empty())
            r.edited = current != doc.first("darktable:history_basic_hash") && current != doc.first("darktable:history_auto_hash");
    } else if (doc.has("crs:HasSettings")) {
        const std::string v = text::lowerAscii(doc.first("crs:HasSettings"));
        if (v == "true") r.edited = true;
        else if (v == "false") r.edited = false;
    }

    r.latitude = parseGps(doc.first("exif:GPSLatitude"));
    r.longitude = parseGps(doc.first("exif:GPSLongitude"));
    if (!r.latitude || !r.longitude) {
        r.latitude.reset();
        r.longitude.reset();
    }
    return r;
}

ProviderRead readSidecarLightcraft(const XmpDocument& doc, int version) {
    ProviderRead r;
    r.version = version;
    if (!doc.ok || !doc.has("lc:flag")) return r;
    const std::string flag = text::lowerAscii(text::trim(doc.first("lc:flag")));
    // The flag has three states, one at a time, so "picked" and "rejected" follow from each other.
    if (flag == "pick") {
        r.picked = true;
        r.rejected = false;
    } else if (flag == "none") {
        r.picked = false;
        r.rejected = false;
    } else if (flag == "reject") {
        r.picked = false;
        r.rejected = true;
    } else {
        return r;  // another value: not guessed, no provider
    }
    r.source = "lightcraft";
    return r;
}

}  // namespace sillage

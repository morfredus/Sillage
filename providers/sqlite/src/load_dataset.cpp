// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include <sqlite3.h>

#include <algorithm>
#include <cctype>
#include <map>
#include <unordered_map>
#include <vector>

#include "sillage/database.h"
#include "sillage/datetime.h"
#include "sillage/exiftool.h"
#include "sillage/text.h"
#include "sillage/sidecars.h"
#include "statement.h"

namespace sillage {

namespace {

// Lowercasing for the fingerprint
// morfPhoto lowercases the file name with Unicode rules before hashing it; names are mostly ASCII, but
// an accented capital must give the same fingerprint on both sides. These are the simple mappings of the
// alphabets a photo library meets (Latin, Greek, Cyrillic); anything else is left as it is.
char32_t lowerOf(char32_t c) {
    if (c >= 'A' && c <= 'Z') return c + 32;
    if (c < 0x80) return c;
    if ((c >= 0xC0 && c <= 0xDE && c != 0xD7)) return c + 32;
    if ((c >= 0x100 && c <= 0x137 && c != 0x130) || (c >= 0x14A && c <= 0x177)) return (c % 2 == 0) ? c + 1 : c;
    if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) return (c % 2 == 1) ? c + 1 : c;
    if (c == 0x178) return 0xFF;
    if ((c >= 0x391 && c <= 0x3A1) || (c >= 0x3A3 && c <= 0x3A9)) return c + 32;
    if (c >= 0x410 && c <= 0x42F) return c + 32;
    if (c >= 0x400 && c <= 0x40F) return c + 80;
    return c;
}

std::string lowerUtf8(const std::string& s) {
    std::string out;
    for (std::size_t i = 0; i < s.size();) {
        const unsigned char b = static_cast<unsigned char>(s[i]);
        const int len = b < 0x80 ? 1 : (b >> 5) == 6 ? 2 : (b >> 4) == 14 ? 3 : (b >> 3) == 30 ? 4 : 1;
        if (b < 0x80) {  // ASCII
            out += static_cast<char>(lowerOf(b));
            ++i;
            continue;
        }
        if (len == 1 || i + static_cast<std::size_t>(len) > s.size()) {  // not valid UTF-8: kept as it is
            out += s[i++];
            continue;
        }
        char32_t c = b & (0xFF >> (len + 1));
        for (int k = 1; k < len; ++k) c = (c << 6) | (static_cast<unsigned char>(s[i + static_cast<std::size_t>(k)]) & 0x3F);
        i += static_cast<std::size_t>(len);
        const char32_t l = lowerOf(c);
        if (l < 0x80) out += static_cast<char>(l);
        else if (l < 0x800) { out += static_cast<char>(0xC0 | (l >> 6)); out += static_cast<char>(0x80 | (l & 0x3F)); }
        else if (l < 0x10000) { out += static_cast<char>(0xE0 | (l >> 12)); out += static_cast<char>(0x80 | ((l >> 6) & 0x3F)); out += static_cast<char>(0x80 | (l & 0x3F)); }
        else { out += static_cast<char>(0xF0 | (l >> 18)); out += static_cast<char>(0x80 | ((l >> 12) & 0x3F)); out += static_cast<char>(0x80 | ((l >> 6) & 0x3F)); out += static_cast<char>(0x80 | (l & 0x3F)); }
    }
    return out;
}

using sqlite_internal::Stmt;

}  // namespace

std::uint64_t fingerprintOf(const std::string& filename, std::int64_t size, const std::string& takenAt) {
    const std::string key = lowerUtf8(filename) + '\x1f' + std::to_string(size) + '\x1f' + takenAt;
    std::uint64_t h = 1469598103934665603ULL;  // FNV-1a 64 bits, offset basis
    for (const char c : key) {
        h ^= static_cast<unsigned char>(c);
        h *= 1099511628211ULL;  // FNV prime
    }
    return h;
}

LoadResult loadDataset(const Database& database, LoadOptions options) {
    LoadResult r;
    sqlite3* db = database.handle();
    const int version = database.schemaVersion();
    if (version < 1) {
        r.error = "the database holds no catalog (schema version 0)";
        return r;
    }
    // The library tables exist from version 7 and the "picked" column from 8. Older: left out, said so.
    bool library = options.library;
    if (library && version < 8) {
        library = false;
        r.warnings.push_back("schema version " + std::to_string(version) + " is older than 8: library columns not loaded");
    }

    // Keywords of each photo's main version (the lowest), grouped by file.
    std::unordered_map<std::int64_t, std::vector<std::string>> keywords;
    if (library) {
        Stmt kq(db,
            "SELECT v.file_id, k.keyword FROM library_keywords k JOIN library_versions v ON v.id = k.version_id "
            "WHERE v.version = (SELECT MIN(version) FROM library_versions WHERE file_id = v.file_id) "
            "ORDER BY k.keyword");
        if (!kq.ok()) {
            r.error = std::string("library keywords: ") + sqlite3_errmsg(db);
            return r;
        }
        while (kq.next()) keywords[kq.integer(0)].push_back(kq.text(1));
    }

    // The provider of each sidecar of each photo (empty when it could not be read): "developed" is told from them.
    std::unordered_map<std::int64_t, std::vector<std::string>> sidecarSources;
    if (library) {
        Stmt sq(db, "SELECT file_id, CASE WHEN readable != 0 THEN COALESCE(source, '') ELSE '' END FROM library_sidecars");
        if (!sq.ok()) {
            r.error = std::string("library sidecars: ") + sqlite3_errmsg(db);
            return r;
        }
        while (sq.next()) sidecarSources[sq.integer(0)].push_back(sq.text(1));
    }

    // What the files of each shot are: a RAW with a JPEG of the same name in the same folder is one shot made of two
    // files. The RAW is "raw+jpeg" and its JPEG twin "jpeg_of_pair" (the profile counts a shot once); a file with no
    // twin is "raw" or "jpeg". Other formats say nothing.
    std::unordered_map<std::int64_t, std::string> fileKinds;
    {
        struct Item {
            std::int64_t id;
            std::string type;
        };
        std::unordered_map<std::string, std::vector<Item>> byStem;  // directory + lowercase name without extension
        Stmt fq(db, "SELECT id, directory, filename, extension, file_type FROM files WHERE state = 'present'");
        if (!fq.ok()) {
            r.error = std::string("file kinds: ") + sqlite3_errmsg(db);
            return r;
        }
        while (fq.next()) {
            std::string name = fq.text(2);
            const std::size_t ext = fq.text(3).size();
            if (ext > 0 && ext < name.size()) name.resize(name.size() - ext);
            for (char& ch : name) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            byStem[fq.text(1) + '\n' + name].push_back({fq.integer(0), fq.text(4)});
        }
        for (const auto& entry : byStem) {
            bool hasRaw = false, hasJpeg = false;
            for (const Item& it : entry.second) {
                hasRaw = hasRaw || it.type == "raw";
                hasJpeg = hasJpeg || it.type == "jpeg";
            }
            for (const Item& it : entry.second) {
                if (it.type == "raw") fileKinds[it.id] = hasJpeg ? "raw+jpeg" : "raw";
                else if (it.type == "jpeg") fileKinds[it.id] = hasRaw ? "jpeg_of_pair" : "jpeg";
            }
        }
    }

    // One pass over the present photos, in chronological order. The file name and size only feed the
    // fingerprint: the dataset itself stays anonymous. Context and subject come from the directory's
    // qualification (null when the directory is not qualified).
    std::string sql =
        "SELECT f.taken_at, f.camera_model, f.lens, f.file_type, f.focal_length, "
        "f.focal_length_35mm, f.aperture, f.iso, f.shutter_speed_s, f.folder_id, "
        "f.filename, f.size, c.context, c.subject, f.id";
    if (library)
        sql += ", lf.versions, lf.main_source, pv.rating, pv.rejected, pv.edited, pv.labels, "
               "CASE WHEN pv.sources LIKE '%\"color_labels\"%' THEN 1 ELSE 0 END, "
               "CASE WHEN pv.sources LIKE '%\"keywords\"%' THEN 1 ELSE 0 END, "
               "(SELECT MAX(edited) FROM library_versions WHERE file_id = f.id), "
               "(SELECT MAX(rating) FROM library_versions WHERE file_id = f.id), pv.picked";
    // Position: the file's own EXIF is authoritative, a sidecar's only fills a gap.
    const int gpsBase = library ? 26 : 15;
    if (options.gps)
        sql += version >= 7
            ? ", COALESCE(f.latitude, lf.gps_latitude), COALESCE(f.longitude, lf.gps_longitude), "
              "CASE WHEN f.latitude IS NOT NULL AND f.longitude IS NOT NULL THEN 'file' ELSE lf.gps_source END"
            : ", f.latitude, f.longitude, CASE WHEN f.latitude IS NOT NULL AND f.longitude IS NOT NULL THEN 'file' END";
    // The make of each camera model: a model is of one make, so the make the photos of that model carry (the most frequent one,
    // when files disagree) is given to every photo of the model, including the exports that lost it. Keyed by the model as the
    // engine names it, so "NIKON D700" and "D700" meet.
    std::unordered_map<std::string, std::string> makeOfModel;
    {
        std::unordered_map<std::string, std::map<std::string, std::int64_t>> votes;
        Stmt mq(db, "SELECT camera_model, make, COUNT(*) FROM files WHERE state = 'present' AND camera_model IS NOT NULL "
                    "AND make IS NOT NULL AND TRIM(make) <> '' GROUP BY camera_model, make");
        while (mq.ok() && mq.next()) {
            const std::string brand = text::makeName(mq.text(1));
            if (!brand.empty()) votes[text::cameraName(mq.text(0))][brand] += mq.integer(2);
        }
        for (const auto& model : votes) {
            const auto best = std::max_element(model.second.begin(), model.second.end(),
                                               [](const auto& a, const auto& b) { return a.second < b.second; });
            makeOfModel[model.first] = best->first;
        }
    }
    // One lens written in several ways ("24-70mm" and "24.0-70.0 mm", another case, another spacing) is one lens: the spelling
    // the most photos carry is the one shown. Nothing is changed in the catalog.
    std::unordered_map<std::string, std::string> lensShown;
    {
        std::unordered_map<std::string, std::pair<std::int64_t, std::string>> best;
        Stmt lq(db, "SELECT lens, COUNT(*) FROM files WHERE state = 'present' AND lens IS NOT NULL AND TRIM(lens) <> '' GROUP BY lens");
        while (lq.ok() && lq.next()) {
            auto& slot = best[text::lensKey(lq.text(0))];
            if (lq.integer(1) > slot.first || (lq.integer(1) == slot.first && lq.text(0) < slot.second)) slot = {lq.integer(1), lq.text(0)};
        }
        for (const auto& entry : best) lensShown[entry.first] = text::trim(entry.second.second);
    }
    // The raw tags ExifTool returned come last: the habits fields (exposure mode, picture style, compensation) are read from them.
    const int rawIdx = gpsBase + (options.gps ? 3 : 0);
    sql += ", f.raw_exif";
    const int makeIdx = rawIdx + 1;
    sql += ", f.make";
    sql += " FROM files f LEFT JOIN folder_contexts c ON c.directory = f.directory";
    if ((library || options.gps) && version >= 7) sql += " LEFT JOIN library_files lf ON lf.file_id = f.id";
    if (library)
        sql += " LEFT JOIN library_versions pv ON pv.file_id = f.id AND pv.version = "
               "(SELECT MIN(version) FROM library_versions WHERE file_id = f.id)";
    // Present, and not in a folder left out of the analyses.
    sql += " WHERE state = 'present' AND folder_id NOT IN (SELECT id FROM folders WHERE analytics_excluded = 1)"
           " ORDER BY f.taken_at IS NULL, f.taken_at, f.id";

    Stmt q(db, sql);
    if (!q.ok()) {
        r.error = std::string("photos: ") + sqlite3_errmsg(db);
        return r;
    }
    DatasetBuilder builder;
    while (q.next()) {
        Photo p;
        if (q.isNull(0)) {
            p.takenAt = Value<std::int64_t>::absent();
        } else {
            const std::optional<std::int64_t> t = parseLocalDateTime(q.text(0));
            p.takenAt = t ? Value<std::int64_t>::known(*t) : Value<std::int64_t>::unusable();
        }
        p.camera = q.isNull(1) ? q.str(1) : Value<std::string>::known(text::cameraName(q.text(1)));  // "NIKON D700" and "D700" are one camera
        if (!q.isNull(1)) {
            const auto brand = makeOfModel.find(text::cameraName(q.text(1)));
            if (brand != makeOfModel.end()) p.make = Value<std::string>::known(brand->second);
        } else if (!q.isNull(makeIdx) && !text::makeName(q.text(makeIdx)).empty()) {
            p.make = Value<std::string>::known(text::makeName(q.text(makeIdx)));  // a make with no model: the make alone
        }
        p.lens = q.str(2);
        if (!q.isNull(2)) {
            const auto shown = lensShown.find(text::lensKey(q.text(2)));
            if (shown != lensShown.end()) p.lens = Value<std::string>::known(shown->second);
        }
        p.fileType = q.str(3);
        p.focalLength = q.dbl(4);
        p.focalLength35 = q.dbl(5);
        p.aperture = q.dbl(6);
        p.iso = q.dbl(7);
        p.shutterSpeedS = q.dbl(8);
        p.folderId = q.i32(9);
        p.fingerprint = Value<std::uint64_t>::known(fingerprintOf(q.text(10), q.integer(11), q.text(0)));
        applyShootingExtras(p, q.isNull(rawIdx) ? std::string() : q.text(rawIdx));
        const auto kind = fileKinds.find(q.integer(14));
        if (kind != fileKinds.end()) p.fileKind = Value<std::string>::known(kind->second);
        p.context = q.str(12);
        p.subject = q.str(13);
        if (library) {
            const bool known = !q.isNull(15);  // a library_files row exists
            p.versions = known ? Value<std::int32_t>::known(static_cast<std::int32_t>(q.integer(15))) : Value<std::int32_t>::absent();
            p.source = q.str(16);
            p.rating = q.i32(17);
            p.rejected = q.flag(18);
            p.edited = q.flag(19);
            p.editedAny = q.flag(23);
            p.ratingMax = q.i32(24);
            p.picked = q.flag(25);
            if (known) {  // no library_files row: the sidecars were never read, nothing to say
                const auto sc = sidecarSources.find(q.integer(14));
                const std::optional<bool> dev = developedState(sc == sidecarSources.end() ? std::vector<std::string>() : sc->second);
                if (dev) p.developed = Value<bool>::known(*dev);
            }
            // Labels and keywords are known only when the main version's provider carries them: an empty
            // list is a known "none", not an unknown.
            if (q.integer(21) != 0) p.colorLabels = Value<std::vector<std::string>>::known(labelNames(static_cast<int>(q.integer(20))));
            if (q.integer(22) != 0) {
                const auto it = keywords.find(q.integer(14));
                p.keywords = Value<std::vector<std::string>>::known(it == keywords.end() ? std::vector<std::string>() : it->second);
            }
        }
        if (options.gps) {
            p.latitude = q.dbl(gpsBase);
            p.longitude = q.dbl(gpsBase + 1);
            p.gpsSource = q.str(gpsBase + 2);
        }
        builder.add(p);
    }

    // Labels of the folders: the label when there is one, else the path.
    Stmt fq(db, "SELECT id, COALESCE(label, path) FROM folders");
    if (fq.ok())
        while (fq.next()) builder.setFolderLabel(static_cast<std::int32_t>(fq.integer(0)), fq.text(1));
    r.dataset = builder.build();
    return r;
}

}  // namespace sillage

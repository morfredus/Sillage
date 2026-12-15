// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "sillage/text.h"

#include <charconv>
#include <cstdint>

namespace sillage::text {

namespace {

// Length in bytes of the white space character that starts at s[i], 0 if there is none.
std::size_t spaceAt(std::string_view s, std::size_t i) {
    const auto c = static_cast<unsigned char>(s[i]);
    if (c == ' ' || (c >= 0x09 && c <= 0x0D)) return 1;
    if (c == 0xC2 && i + 1 < s.size()) {  // U+0085 next line, U+00A0 no-break space
        const auto d = static_cast<unsigned char>(s[i + 1]);
        if (d == 0x85 || d == 0xA0) return 2;
    }
    if (c == 0xE1 && i + 2 < s.size() && static_cast<unsigned char>(s[i + 1]) == 0x9A &&
        static_cast<unsigned char>(s[i + 2]) == 0x80)
        return 3;  // U+1680
    if (c == 0xE2 && i + 2 < s.size()) {
        const auto d = static_cast<unsigned char>(s[i + 1]);
        const auto e = static_cast<unsigned char>(s[i + 2]);
        if (d == 0x80 && ((e >= 0x80 && e <= 0x8A) || e == 0xA8 || e == 0xA9 || e == 0xAF)) return 3;  // U+2000-200A, 2028, 2029, 202F
        if (d == 0x81 && e == 0x9F) return 3;                                                         // U+205F
    }
    if (c == 0xE3 && i + 2 < s.size() && static_cast<unsigned char>(s[i + 1]) == 0x80 &&
        static_cast<unsigned char>(s[i + 2]) == 0x80)
        return 3;  // U+3000
    return 0;
}

// The ASCII letters of U+00C0 to U+017F, one entry per code point, empty where there is no plain letter to give.
const char* const kLatinFold[] = {
    "a", "a", "a", "a", "a", "a", "ae", "c",
    "e", "e", "e", "e", "i", "i", "i", "i",
    "d", "n", "o", "o", "o", "o", "o", "",
    "o", "u", "u", "u", "u", "y", "", "ss",
    "a", "a", "a", "a", "a", "a", "ae", "c",
    "e", "e", "e", "e", "i", "i", "i", "i",
    "d", "n", "o", "o", "o", "o", "o", "",
    "o", "u", "u", "u", "u", "y", "", "y",
    "a", "a", "a", "a", "a", "a", "c", "c",
    "c", "c", "c", "c", "c", "c", "d", "d",
    "d", "d", "e", "e", "e", "e", "e", "e",
    "e", "e", "e", "e", "g", "g", "g", "g",
    "g", "g", "g", "g", "h", "h", "", "",
    "i", "i", "i", "i", "i", "i", "i", "i",
    "i", "i", "", "", "j", "j", "k", "k",
    "", "l", "l", "l", "l", "l", "l", "",
    "", "l", "l", "n", "n", "n", "n", "n",
    "n", "", "", "", "o", "o", "o", "o",
    "o", "o", "oe", "oe", "r", "r", "r", "r",
    "r", "r", "s", "s", "s", "s", "s", "s",
    "s", "s", "t", "t", "t", "t", "", "",
    "u", "u", "u", "u", "u", "u", "u", "u",
    "u", "u", "u", "u", "w", "w", "y", "y",
    "y", "z", "z", "z", "z", "z", "z", "",
};

}  // namespace

std::string fold(std::string_view s) {
    constexpr std::size_t kEntries = sizeof(kLatinFold) / sizeof(kLatinFold[0]);
    std::string out;
    out.reserve(s.size());
    bool pendingSpace = false;
    for (std::size_t i = 0; i < s.size();) {
        if (const std::size_t n = spaceAt(s, i)) {
            pendingSpace = !out.empty();
            i += n;
            continue;
        }
        if (pendingSpace) {
            out += ' ';
            pendingSpace = false;
        }
        const auto c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            out += c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : static_cast<char>(c);
            ++i;
        } else if ((c == 0xC3 || c == 0xC4 || c == 0xC5) && i + 1 < s.size() && (static_cast<unsigned char>(s[i + 1]) & 0xC0) == 0x80) {
            const std::size_t cp = ((c & 0x1Fu) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3Fu);
            if (cp >= 0xC0 && cp - 0xC0 < kEntries && *kLatinFold[cp - 0xC0]) out += kLatinFold[cp - 0xC0];
            else out.append(s.substr(i, 2));
            i += 2;
        } else {
            out += static_cast<char>(c);
            ++i;
        }
    }
    return out;
}

std::string trim(std::string_view s) {
    std::size_t begin = 0;
    while (begin < s.size()) {
        const std::size_t n = spaceAt(s, begin);
        if (n == 0) break;
        begin += n;
    }
    // Walk back over the end: try each possible start of a trailing space sequence.
    std::size_t end = s.size();
    for (;;) {
        bool cut = false;
        for (std::size_t len = 1; len <= 3 && len <= end - begin; ++len) {
            const std::size_t at = end - len;
            if (spaceAt(s.substr(0, end), at) == len) {
                end = at;
                cut = true;
                break;
            }
        }
        if (!cut) break;
    }
    return std::string(s.substr(begin, end - begin));
}

std::optional<std::string> nonEmpty(std::string_view s) {
    std::string t = trim(s);
    if (t.empty()) return std::nullopt;
    return t;
}

std::string lowerAscii(std::string_view s) {
    std::string r(s);
    for (char& c : r)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return r;
}

std::string upperAscii(std::string_view s) {
    std::string r(s);
    for (char& c : r)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return r;
}

std::string validUtf8(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    std::size_t i = 0;
    while (i < s.size()) {
        const auto c = static_cast<unsigned char>(s[i]);
        std::size_t len = 0;
        std::uint32_t cp = 0;
        if (c < 0x80) { len = 1; cp = c; }
        else if (c >= 0xC2 && c <= 0xDF) { len = 2; cp = c & 0x1F; }
        else if (c >= 0xE0 && c <= 0xEF) { len = 3; cp = c & 0x0F; }
        else if (c >= 0xF0 && c <= 0xF4) { len = 4; cp = c & 0x07; }
        bool ok = len != 0 && i + len <= s.size();
        for (std::size_t k = 1; ok && k < len; ++k) {
            const auto d = static_cast<unsigned char>(s[i + k]);
            if ((d & 0xC0) != 0x80) ok = false;
            else cp = (cp << 6) | (d & 0x3F);
        }
        if (ok && len == 3 && (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF))) ok = false;
        if (ok && len == 4 && (cp < 0x10000 || cp > 0x10FFFF)) ok = false;
        if (ok) {
            out.append(s.substr(i, len));
            i += len;
        } else {
            out += "\xEF\xBF\xBD";
            ++i;
        }
    }
    return out;
}

std::optional<int> toInt(std::string_view s) {
    const std::string t = trim(s);
    std::string_view v = t;
    if (!v.empty() && v.front() == '+') v.remove_prefix(1);
    if (v.empty()) return std::nullopt;
    int out = 0;
    const auto r = std::from_chars(v.data(), v.data() + v.size(), out);
    if (r.ec != std::errc() || r.ptr != v.data() + v.size()) return std::nullopt;
    return out;
}

std::optional<double> toDouble(std::string_view s) {
    const std::string t = trim(s);
    std::string_view v = t;
    if (!v.empty() && v.front() == '+') v.remove_prefix(1);
    if (v.empty()) return std::nullopt;
    double out = 0;
    const auto r = std::from_chars(v.data(), v.data() + v.size(), out);
    if (r.ec != std::errc() || r.ptr != v.data() + v.size()) return std::nullopt;
    return out;
}

std::string join(const std::vector<std::string>& parts, char separator) {
    std::string out;
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (i) out += separator;
        out += parts[i];
    }
    return out;
}

std::vector<std::string> split(std::string_view s, char separator) {
    std::vector<std::string> parts;
    std::size_t from = 0;
    for (;;) {
        const std::size_t at = s.find(separator, from);
        if (at == std::string_view::npos) {
            parts.emplace_back(s.substr(from));
            return parts;
        }
        parts.emplace_back(s.substr(from, at - from));
        from = at + 1;
    }
}

bool startsWith(std::string_view s, std::string_view prefix) {
    return s.size() >= prefix.size() && s.substr(0, prefix.size()) == prefix;
}
bool endsWith(std::string_view s, std::string_view suffix) {
    return s.size() >= suffix.size() && s.substr(s.size() - suffix.size()) == suffix;
}

std::string cameraName(std::string_view model) {
    static const char* const makes[] = {"nikon", "canon", "sony", "olympus", "fujifilm", "pentax", "panasonic", "leica",
                                        "samsung", "ricoh", "kodak", "minolta", "konica", "sigma", "casio", "hasselblad"};
    const std::string name = trim(model);
    const std::size_t space = name.find(' ');
    if (space == std::string::npos) return name;
    const std::string first = lowerAscii(name.substr(0, space));
    for (const char* make : makes) {
        if (first != make) continue;
        const std::string rest = trim(std::string_view(name).substr(space));
        return rest.empty() ? name : rest;
    }
    return name;
}

}  // namespace sillage::text

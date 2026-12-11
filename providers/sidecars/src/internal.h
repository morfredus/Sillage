// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Helpers shared by the readers (internal, not installed).
#pragma once

#include <algorithm>
#include <optional>
#include <string>
#include <vector>

#include "sillage/sidecars.h"
#include "sillage/text.h"

namespace sillage::detail {

// Largest sidecar read: an XMP is a few tens of KB, a few MB with the whole development history.
constexpr std::size_t kMaxSidecarBytes = 16u * 1024 * 1024;

inline std::optional<std::string> nonEmpty(std::string_view s) {
    std::string t = text::trim(s);
    if (t.empty()) return std::nullopt;
    return t;
}

// Trimmed, empty ones dropped, duplicates removed, order kept.
inline std::vector<std::string> cleaned(const std::vector<std::string>& in) {
    std::vector<std::string> out;
    for (const std::string& v : in) {
        std::string t = text::trim(v);
        if (!t.empty() && std::find(out.begin(), out.end(), t) == out.end()) out.push_back(std::move(t));
    }
    return out;
}

// darktable's own tags (format, changed, auto-applied...) are not the person's keywords: never shown.
inline bool isDarktableInternalKeyword(const std::string& k) {
    return k == "darktable" || text::startsWith(k, "darktable | ");
}

}  // namespace sillage::detail

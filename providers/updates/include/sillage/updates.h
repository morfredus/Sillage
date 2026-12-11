// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// New-version check, the part that needs no network: comparing versions and reading the releases of a repository.
// The application asks GitHub and hands the answer here; nothing in this file touches the network or a file.
#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace sillage {

// "0.9.0-rc.2" against "v0.9.0": negative, 0 or positive. A final release is newer than its candidates, and rc.9
// is older than rc.10. A part that is not a number counts as 0.
int compareVersions(std::string_view a, std::string_view b);

struct Release {
    std::string version;  // as tagged, without the leading "v"
    std::string url;      // page of the release
    std::string notes;    // the release text (Markdown): what changes
};

// `json` is the answer of GET /repos/<owner>/<repo>/releases. Gives the newest published release that is newer than
// `current`, or nothing (also when the answer is not a list of releases). Candidates (beta, rc) are only considered
// when `current` is one itself or when `includePrereleases` is set: by default a user of a final version is not
// told about a candidate. Drafts, and addresses outside https://github.com/, are ignored.
std::optional<Release> newerRelease(std::string_view json, std::string_view current, bool includePrereleases = false);

// A release text is written in English, then `---`, then French. Gives the half in `language` ("fr", else English),
// cut before the list of downloads, trimmed.
std::string releaseNotesFor(std::string_view body, std::string_view language);

}  // namespace sillage

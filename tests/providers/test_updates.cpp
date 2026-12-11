// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include <string>

#include "check.h"
#include "sillage/updates.h"

using namespace sillage;

int main() {
    // Versions
    CHECK(compareVersions("0.9.0", "0.8.0") > 0);
    CHECK(compareVersions("v0.10.0", "0.9.9") > 0);              // numbers, not text
    CHECK_EQ(compareVersions("v1.0.0", "1.0.0"), 0);
    CHECK_EQ(compareVersions("1.0", "1.0.0"), 0);                 // a missing part is 0
    CHECK(compareVersions("0.9.0", "0.9.0-rc.2") > 0);            // a final release is newer than its candidates
    CHECK(compareVersions("0.9.0-rc.10", "0.9.0-rc.9") > 0);      // rc.9 is older than rc.10
    CHECK(compareVersions("0.9.0-rc.1", "0.9.0-beta.4") > 0);     // words compare as text: rc after beta
    CHECK(compareVersions("0.9.0-rc.1", "0.9.0-rc") > 0);         // more identifiers: newer
    CHECK(compareVersions("0.9.0-1", "0.9.0-beta") < 0);          // a number is older than a word
    CHECK(compareVersions("x.y.z", "0.0.0") == 0);                // nothing readable: 0

    // Which release is announced
    const std::string json = R"([
      {"tag_name":"v0.9.0","html_url":"https://github.com/o/r/releases/tag/v0.9.0","body":"nine","draft":false,"prerelease":false},
      {"tag_name":"v0.10.0-rc.1","html_url":"https://github.com/o/r/releases/tag/v0.10.0-rc.1","body":"rc","prerelease":true},
      {"tag_name":"v0.8.0","html_url":"https://github.com/o/r/releases/tag/v0.8.0","body":"eight"},
      {"tag_name":"v0.11.0","html_url":"https://github.com/o/r/releases/tag/v0.11.0","body":"draft","draft":true},
      {"tag_name":"v0.12.0","html_url":"https://evil.example/x","body":"elsewhere"},
      {"tag_name":123,"html_url":"https://github.com/o/r/x"}, 7, null
    ])";
    const std::optional<Release> final = newerRelease(json, "0.8.0");
    CHECK(final && final->version == "0.9.0" && final->notes == "nine");
    CHECK(final && final->url == "https://github.com/o/r/releases/tag/v0.9.0");
    const std::optional<Release> withCandidates = newerRelease(json, "0.8.0", true);
    CHECK(withCandidates && withCandidates->version == "0.10.0-rc.1");                // asked for: the candidate wins
    const std::optional<Release> onCandidate = newerRelease(json, "0.9.0-rc.1");      // a candidate user hears about candidates
    CHECK(onCandidate && onCandidate->version == "0.10.0-rc.1");
    CHECK(!newerRelease(json, "0.9.0"));                                              // up to date: only a candidate is newer, not asked for
    CHECK(!newerRelease(json, "1.0.0", true));
    // An answer that is not a list says nothing, and never throws.
    CHECK(!newerRelease("", "0.1.0"));
    CHECK(!newerRelease("{\"message\":\"rate limit\"}", "0.1.0"));
    CHECK(!newerRelease("not json", "0.1.0"));

    // The release text
    const std::string body = "English text.\r\n\r\n### Downloads\r\n- a.zip\r\n\r\n---\r\n\r\nTexte français.\r\n\r\n### Téléchargements\r\n- a.zip\r\n";
    CHECK_EQ(releaseNotesFor(body, "en"), std::string("English text."));
    CHECK_EQ(releaseNotesFor(body, "fr"), std::string("Texte français."));
    CHECK_EQ(releaseNotesFor(body, "de"), std::string("English text."));              // no translation: English
    CHECK_EQ(releaseNotesFor("  only one language  ", "fr"), std::string("only one language"));
    return TEST_RESULT();
}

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

    // The file that replaces this copy: the right one for the platform, of that version only, and nothing when unsure.
    const std::string withFiles = R"([
      {"tag_name":"v0.10.0-beta.4","html_url":"https://github.com/o/r/releases/tag/v0.10.0-beta.4","body":"b4","prerelease":true,"assets":[
        {"name":"sillage-0.10.0-beta.4-win64-setup.exe","browser_download_url":"https://github.com/o/r/releases/download/v0.10.0-beta.4/sillage-0.10.0-beta.4-win64-setup.exe","size":47000000},
        {"name":"sillage-0.10.0-beta.4-win64-portable.zip","browser_download_url":"https://github.com/o/r/releases/download/v0.10.0-beta.4/sillage-0.10.0-beta.4-win64-portable.zip","size":52000000},
        {"name":"sillage-0.10.0-beta.4-linux-amd64.deb","browser_download_url":"https://github.com/o/r/releases/download/v0.10.0-beta.4/sillage-0.10.0-beta.4-linux-amd64.deb","size":9000000},
        {"name":"sillage-0.10.0-beta.4-linux-amd64.deb.asc","browser_download_url":"https://github.com/o/r/releases/download/v0.10.0-beta.4/sillage-0.10.0-beta.4-linux-amd64.deb.asc","size":833},
        {"name":"sillage-0.10.0-beta.4-linux-arm64.deb","browser_download_url":"https://github.com/o/r/releases/download/v0.10.0-beta.4/sillage-0.10.0-beta.4-linux-arm64.deb","size":8800000},
        {"name":"sillage-0.10.0-beta.4-x86_64.AppImage","browser_download_url":"https://github.com/o/r/releases/download/v0.10.0-beta.4/sillage-0.10.0-beta.4-x86_64.AppImage","size":61000000},
        {"name":"sillage-0.10.0-beta.3-win64-setup.exe","browser_download_url":"https://github.com/o/r/releases/download/v0.10.0-beta.3/sillage-0.10.0-beta.3-win64-setup.exe","size":1},
        {"name":"SHA256SUMS.txt","browser_download_url":"https://github.com/o/r/releases/download/v0.10.0-beta.4/SHA256SUMS.txt","size":600},
        {"name":"sillage-0.10.0-beta.4-evil.exe","browser_download_url":"https://evil.example/x.exe","size":1}, 7, null, {"name":5}
      ]}
    ])";
    const std::optional<Release> offered = newerRelease(withFiles, "0.10.0-beta.3");
    CHECK(offered && offered->version == "0.10.0-beta.4");
    CHECK(offered && offered->assets.size() == 8);          // the ones that have a name and a github address
    const auto pick = [&](const char* os, const char* arch, const char* packaging) {
        const std::optional<Asset> a = offered ? chooseAsset(*offered, Platform{os, arch, packaging}) : std::nullopt;
        return a ? a->name : std::string();
    };
    CHECK_EQ(pick("windows", "x86_64", "installer"), std::string("sillage-0.10.0-beta.4-win64-setup.exe"));   // not the beta.3 one
    CHECK_EQ(pick("windows", "x86_64", "portable"), std::string("sillage-0.10.0-beta.4-win64-portable.zip"));
    CHECK_EQ(pick("linux", "x86_64", "deb"), std::string("sillage-0.10.0-beta.4-linux-amd64.deb"));           // not the signature
    CHECK_EQ(pick("linux", "arm64", "deb"), std::string("sillage-0.10.0-beta.4-linux-arm64.deb"));
    CHECK_EQ(pick("linux", "x86_64", "appimage"), std::string("sillage-0.10.0-beta.4-x86_64.AppImage"));
    CHECK(pick("linux", "arm64", "appimage").empty());     // no such file: the page is offered
    CHECK(pick("windows", "arm64", "installer").empty());
    CHECK(pick("linux", "x86_64", "").empty());            // unsure how it was installed: no guess
    CHECK(pick("macos", "arm64", "installer").empty());
    const std::optional<Asset> sized = chooseAsset(*offered, Platform{"windows", "x86_64", "installer"});
    CHECK(sized && sized->size == 47000000 && sized->url.rfind("https://github.com/", 0) == 0);
    CHECK(!chooseAsset(Release{"1.0.0", "https://github.com/o/r", "", {}}, Platform{"windows", "x86_64", "installer"}));  // no file attached

    // The release text
    const std::string body = "English text.\r\n\r\n### Downloads\r\n- a.zip\r\n\r\n---\r\n\r\nTexte français.\r\n\r\n### Téléchargements\r\n- a.zip\r\n";
    CHECK_EQ(releaseNotesFor(body, "en"), std::string("English text."));
    CHECK_EQ(releaseNotesFor(body, "fr"), std::string("Texte français."));
    CHECK_EQ(releaseNotesFor(body, "de"), std::string("English text."));              // no translation: English
    CHECK_EQ(releaseNotesFor("  only one language  ", "fr"), std::string("only one language"));
    return TEST_RESULT();
}

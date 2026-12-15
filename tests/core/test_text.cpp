// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The small text helpers every provider and the command line share.
#include "check.h"
#include "sillage/text.h"

using namespace sillage;

int main() {
    CHECK_EQ(text::trim("  Paris \t"), std::string("Paris"));
    CHECK(!text::nonEmpty("").has_value());
    CHECK(!text::nonEmpty(" \t ").has_value());     // only white space: nothing
    const auto paris = text::nonEmpty(" Paris ");
    CHECK(paris.has_value() && *paris == "Paris");

    const auto parts = text::split("a,b,,c", ',');
    CHECK_EQ(parts.size(), std::size_t(4));
    CHECK_EQ(parts[2], std::string());
    CHECK_EQ(text::split("", ',').size(), std::size_t(1));    // one empty part: the caller decides what that means
    CHECK_EQ(text::split("a,", ',').size(), std::size_t(2));

    // The comparison key: case, accents and spacing do not matter, the characters outside the Latin letters are kept.
    CHECK_EQ(text::fold("Street Photography"), std::string("street photography"));
    CHECK_EQ(text::fold("  street \t photography "), std::string("street photography"));
    CHECK_EQ(text::fold("\xC3\x89t\xC3\xA9"), std::string("ete"));                          // Ete with accents
    CHECK_EQ(text::fold("\xC3\x80 la Cr\xC3\xA8me \xC5\x92uvre"), std::string("a la creme oeuvre"));  // grave, ligature
    CHECK_EQ(text::fold("Stra\xC3\x9F" "e"), std::string("strasse"));                       // sharp s
    CHECK_EQ(text::fold("\xC4\x8C" "esk\xC3\xA9"), std::string("ceske"));                  // Latin Extended-A
    CHECK_EQ(text::fold("\xE6\x97\xA5\xE6\x9C\xAC"), std::string("\xE6\x97\xA5\xE6\x9C\xAC"));  // not Latin: kept as it is
    CHECK_EQ(text::fold(""), std::string());
    CHECK_EQ(text::fold("\xC3"), std::string("\xC3"));                                    // a cut sequence is not lost
    CHECK_EQ(text::cameraName("NIKON D700"), std::string("D700"));
    CHECK_EQ(text::cameraName("Nikon D700"), std::string("D700"));
    CHECK_EQ(text::cameraName("D700"), std::string("D700"));
    CHECK_EQ(text::cameraName("Canon EOS R5"), std::string("EOS R5"));
    CHECK_EQ(text::cameraName("ILCE-7M3"), std::string("ILCE-7M3"));        // no make in it: unchanged
    CHECK_EQ(text::cameraName("NIKON"), std::string("NIKON"));              // nothing would be left: unchanged
    CHECK_EQ(text::cameraName("Nikonos V"), std::string("Nikonos V"));       // a word that only starts like a make
    CHECK_EQ(text::lensKey("AF-S NIKKOR 24-70mm f/2.8G ED"), text::lensKey("AF-S Nikkor 24-70 mm F/2.8G ED"));
    CHECK_EQ(text::lensKey("AF-S Nikkor 24-70mm f/2.8G ED"), text::lensKey("af-s nikkor 24.0-70.0mm f/2.8g ed"));
    CHECK_EQ(text::lensKey("Tamron  SP 35mm F/1.4 Di"), text::lensKey("TAMRON SP 35mm f/1.4 Di"));   // f/1.4 keeps its 4
    CHECK(text::lensKey("24-70mm f/2.8G") != text::lensKey("24-70mm f/2.8E"));                     // a letter of the name tells two lenses
    CHECK(text::lensKey("50mm f/1.8") != text::lensKey("50mm f/1.4"));
    CHECK(text::lensKey("35mm f/10") != text::lensKey("35mm f/1"));                                 // "10" is not "1.0"
    CHECK_EQ(text::makeName("NIKON CORPORATION"), std::string("Nikon"));
    CHECK_EQ(text::makeName("OLYMPUS IMAGING CORP."), std::string("Olympus"));
    CHECK_EQ(text::makeName("FUJIFILM"), std::string("Fujifilm"));
    CHECK_EQ(text::makeName("OM Digital Solutions"), std::string("OM System"));
    CHECK_EQ(text::makeName("Canon"), std::string("Canon"));
    CHECK_EQ(text::makeName("RICOH IMAGING COMPANY, LTD."), std::string("Ricoh"));
    CHECK_EQ(text::makeName("ACME OPTICS CO., LTD."), std::string("Acme Optics"));   // unknown: company words and capitals go
    CHECK_EQ(text::makeName("Zeiss"), std::string("Zeiss"));
    CHECK_EQ(text::makeName("  "), std::string());
    return 0;
}

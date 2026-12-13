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
    return 0;
}

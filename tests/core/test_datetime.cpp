// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include <cstdint>

#include "check.h"
#include "sillage/datetime.h"

using sillage::CivilTime;
using sillage::parseLocalDateTime;

static std::int64_t at(const char* text) {
    const auto t = parseLocalDateTime(text);
    CHECK(t.has_value());
    return t.value_or(-1);
}

int main() {
    // Known anchors.
    CHECK_EQ(at("1970-01-01 00:00:00"), 0);
    CHECK_EQ(at("2000-01-01 00:00:00"), 946684800);
    CHECK_EQ(at("1969-12-31 23:59:59"), -1);

    // The accepted spellings of one instant.
    const std::int64_t shot = at("2016-08-11 13:31:04");
    CHECK_EQ(at("2016-08-11T13:31:04"), shot);
    CHECK_EQ(at("2016:08:11 13:31:04"), shot);
    CHECK_EQ(at("2016-08-11T13:31:04.250"), shot);  // fractional seconds are dropped
    CHECK_EQ(at("2016-08-11"), shot - (13 * 3600 + 31 * 60 + 4));  // date only: midnight

    // Leap years.
    CHECK(parseLocalDateTime("2024-02-29").has_value());
    CHECK(parseLocalDateTime("2000-02-29").has_value());
    CHECK(!parseLocalDateTime("2023-02-29").has_value());
    CHECK(!parseLocalDateTime("1900-02-29").has_value());

    // Refused: the value would be guessed or would mean something else.
    for (const char* bad : {"", "abc", "2016-08-1", "2016-08-11x", "2016-08:11", "0000-01-01",
                            "2016-13-01", "2016-00-10", "2016-04-31", "2016-08-11 24:00:00",
                            "2016-08-11 13:60:00", "2016-08-11 13:31:60", "2016-08-11 13:31",
                            "2016-08-11 13:31:04Z", "2016-08-11 13:31:04+02:00",
                            "2016-08-11 13:31:04.", "2016-08-11  13:31:04"}) {
        if (parseLocalDateTime(bad).has_value()) {
            std::cerr << "should be refused: '" << bad << "'\n";
            ++sillage_test::failures();
        }
    }

    // Seconds to calendar fields, and back, over four centuries including dates before 1970.
    const CivilTime t = sillage::civilFromLocalSeconds(shot);
    CHECK_EQ(t.year, 2016);
    CHECK_EQ(t.month, 8);
    CHECK_EQ(t.day, 11);
    CHECK_EQ(t.hour, 13);
    CHECK_EQ(t.minute, 31);
    CHECK_EQ(t.second, 4);
    const CivilTime before = sillage::civilFromLocalSeconds(-1);
    CHECK_EQ(before.year, 1969);
    CHECK_EQ(before.month, 12);
    CHECK_EQ(before.day, 31);
    CHECK_EQ(before.second, 59);
    for (std::int64_t s = -9000000000LL; s < 20000000000LL; s += 86399 * 31 + 17) {
        if (sillage::localSecondsFromCivil(sillage::civilFromLocalSeconds(s)) != s) {
            std::cerr << "round trip failed for " << s << "\n";
            ++sillage_test::failures();
        }
    }
    return TEST_RESULT();
}

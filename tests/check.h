// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Minimal test helpers: no framework, a test is an executable that returns 0 when every check holds.
#pragma once

#include <iostream>

namespace sillage_test {
inline int& failures() {
    static int n = 0;
    return n;
}
}  // namespace sillage_test

#define CHECK(cond)                                                                    \
    do {                                                                               \
        if (!(cond)) {                                                                 \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " #cond "\n"; \
            ++sillage_test::failures();                                                \
        }                                                                              \
    } while (0)

// A check with a message of its own (a std::string), when the condition alone says too little.
#define CHECK_MSG(cond, msg)                                                                  \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " << (msg) << "\n";  \
            ++sillage_test::failures();                                                       \
        }                                                                                     \
    } while (0)

// Compares with == and prints both values on failure (they must be streamable).
#define CHECK_EQ(a, b)                                                                       \
    do {                                                                                     \
        const auto& va_ = (a);                                                               \
        const auto& vb_ = (b);                                                               \
        if (!(va_ == vb_)) {                                                                 \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK_EQ failed: " #a " == " #b   \
                      << "\n  left:  " << va_ << "\n  right: " << vb_ << "\n";               \
            ++sillage_test::failures();                                                      \
        }                                                                                    \
    } while (0)

#define TEST_RESULT() (sillage_test::failures() == 0 ? 0 : 1)

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Smoke test: the engine builds without Qt and exposes the version of the VERSION file.
#include <cstdio>
#include <cstring>

#include "sillage/version.h"

int main() {
    if (std::strcmp(sillage::version(), SILLAGE_EXPECTED_VERSION) != 0) {
        std::fprintf(stderr, "version() = '%s', expected '%s'\n", sillage::version(),
                     SILLAGE_EXPECTED_VERSION);
        return 1;
    }
    return 0;
}

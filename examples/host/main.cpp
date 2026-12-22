// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include <iostream>

#include "sillage/engine.h"

int main() {
    sillage::Engine engine;
    std::cout << engine.call(R"({"v":1,"op":"describe"})") << "\n";
    return 0;
}

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Shared by the examples: only file reading and printing, nothing about the engine.
#pragma once

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "sillage/analysis.h"

inline std::string readFile(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

inline void print(const std::string& title, const sillage::Counts& counts) {
    std::cout << title << " (known " << counts.known << " of " << counts.total << ")\n";
    for (const sillage::CountRow& row : counts.rows) std::cout << "  " << row.label << ": " << row.count << "\n";
}

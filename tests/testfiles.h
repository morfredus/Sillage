// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// Test helpers: temporary folders, small file reads and writes, and tiny JPEG files that hold only an EXIF block,
// so a test can give ExifTool something real to read.
#pragma once

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

namespace fs = std::filesystem;

namespace sillage::testing {

// A new empty folder under the system temporary folder, named with the clock so two runs never share one.
inline fs::path tempDir(const std::string& prefix) {
    const fs::path dir = fs::temp_directory_path() / (prefix + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(dir);
    return dir;
}

inline std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

inline void put16(std::string& s, unsigned v) { s += static_cast<char>(v & 0xFF); s += static_cast<char>((v >> 8) & 0xFF); }
inline void put32(std::string& s, unsigned v) { put16(s, v & 0xFFFF); put16(s, (v >> 16) & 0xFFFF); }

// A JPEG that holds only an EXIF block: IFD0 with Model and a pointer to an Exif IFD with DateTimeOriginal.
inline std::string jpegWith(const std::string& model, const std::string& date) {
    std::string tiff = "II";
    put16(tiff, 42);
    put32(tiff, 8);
    const std::string modelText = model + '\0', dateText = date + '\0';
    const unsigned ifd0 = 8, ifd0Size = 2 + 2 * 12 + 4;
    const unsigned modelAt = ifd0 + ifd0Size;
    const unsigned exifIfd = modelAt + static_cast<unsigned>(modelText.size());
    const unsigned exifSize = 2 + 12 + 4;
    const unsigned dateAt = exifIfd + exifSize;
    put16(tiff, 2);
    put16(tiff, 0x0110); put16(tiff, 2); put32(tiff, static_cast<unsigned>(modelText.size())); put32(tiff, modelAt);
    put16(tiff, 0x8769); put16(tiff, 4); put32(tiff, 1); put32(tiff, exifIfd);
    put32(tiff, 0);
    tiff += modelText;
    put16(tiff, 1);
    put16(tiff, 0x9003); put16(tiff, 2); put32(tiff, static_cast<unsigned>(dateText.size())); put32(tiff, dateAt);
    put32(tiff, 0);
    tiff += dateText;
    const std::string payload = std::string("Exif\0\0", 6) + tiff;
    std::string jpeg = "\xFF\xD8\xFF\xE1";
    jpeg += static_cast<char>(((payload.size() + 2) >> 8) & 0xFF);
    jpeg += static_cast<char>((payload.size() + 2) & 0xFF);
    jpeg += payload;
    jpeg += "\xFF\xD9";
    return jpeg;
}

inline void writeFile(const fs::path& p, const std::string& bytes) {
    std::ofstream f(p, std::ios::binary);
    f << bytes;
}

inline std::string u8(const fs::path& p) { const auto s = p.u8string(); return std::string(s.begin(), s.end()); }


}  // namespace sillage::testing

// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <QByteArray>
#include <QVariantList>
#include <QVector>

namespace sillage::app {

// A table a person can take away: the first row is the header. A cell is a text, a number (int or double) or nothing
// (an empty QVariant: no value, never a zero).
using CsvTable = QVector<QVariantList>;

// International: "," between the cells, "." in a decimal number. French: ";" between the cells, "," in a decimal number, and
// a byte order mark so that Excel reads the accents.
enum class CsvFormat { International, French };

// The format kept in the settings; the first time, the French one for a language that writes the decimal comma.
CsvFormat csvFormat();
void setCsvFormat(CsvFormat format);

// The file as UTF-8 bytes, lines ended by CRLF. A text with the separator, a quote or a line break is quoted; a text that
// a spreadsheet would run as a formula ("=...", "@...", "+SUM") gets a leading apostrophe.
QByteArray csvBytes(const CsvTable& table, CsvFormat format);

}  // namespace sillage::app

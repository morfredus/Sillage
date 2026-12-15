// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The CSV file: the two formats, the quotes, the numbers, and what a spreadsheet must not run.
#include <QCoreApplication>
#include <QLocale>
#include <QSettings>

#include "CsvTable.h"
#include "check.h"

using namespace sillage::app;

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("sillage-test"));
    QCoreApplication::setApplicationName(QStringLiteral("test-csv"));
    QSettings().clear();

    const CsvTable table = {{QStringLiteral("Lens"), QStringLiteral("Photos"), QStringLiteral("Aperture")},
                            {QStringLiteral("24-70mm, f/2.8"), qlonglong(1240), 2.8},
                            {QStringLiteral("He said \"hi\""), 3, QVariant()},
                            {QStringLiteral("Zoom\nnew line"), 0, 0.5}};
    CHECK_EQ(csvBytes(table, CsvFormat::International).toStdString(),
             std::string("Lens,Photos,Aperture\r\n\"24-70mm, f/2.8\",1240,2.8\r\n\"He said \"\"hi\"\"\",3,\r\n\"Zoom\nnew line\",0,0.5\r\n"));
    // French: ";" between the cells, a comma in the decimals, no quote for a comma, and the byte order mark first.
    const std::string french = csvBytes(table, CsvFormat::French).toStdString();
    CHECK_EQ(french.substr(0, 3), std::string("\xEF\xBB\xBF"));
    CHECK_EQ(french.substr(3), std::string("Lens;Photos;Aperture\r\n24-70mm, f/2.8;1240;2,8\r\n\"He said \"\"hi\"\"\";3;\r\n\"Zoom\nnew line\";0;0,5\r\n"));
    // Accents survive as UTF-8.
    CHECK(csvBytes({{QStringLiteral("Boîtier")}}, CsvFormat::International).startsWith("Bo\xC3\xAEtier"));

    // A text a spreadsheet would run as a formula gets an apostrophe; a negative range is only text and stays.
    const std::string guarded = csvBytes({{QStringLiteral("=1+1"), QStringLiteral("@cmd"), QStringLiteral("+SUM(A1)"), QStringLiteral("-1 to 0"), QStringLiteral("-cmd")}},
                                         CsvFormat::International).toStdString();
    CHECK_EQ(guarded, std::string("'=1+1,'@cmd,'+SUM(A1),-1 to 0,'-cmd\r\n"));

    // The format is kept in the settings; without a choice it follows the decimal comma of the language.
    QLocale::setDefault(QLocale(QLocale::French, QLocale::France));
    CHECK(csvFormat() == CsvFormat::French);
    QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
    CHECK(csvFormat() == CsvFormat::International);
    setCsvFormat(CsvFormat::French);
    CHECK(csvFormat() == CsvFormat::French);
    setCsvFormat(CsvFormat::International);
    CHECK(csvFormat() == CsvFormat::International);
    QSettings().clear();
    return TEST_RESULT();
}

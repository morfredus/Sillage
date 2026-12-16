// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#pragma once

#include <QString>
#include <QVector>

#include "BarChart.h"

namespace sillage::app {

// One piece of the profile page, as the report takes it: a heading, a paragraph (rich text), a note in smaller grey, or a bar chart.
struct ReportBlock {
    enum class Kind { Heading, Text, Note, Chart };
    Kind kind = Kind::Text;
    QString html;       // Heading: the plain title. Text and Note: rich text.
    QVector<Bar> bars;  // Chart
};

struct ReportInfo {
    QString title;       // "Profile"
    QString catalog;     // the name of the catalog
    QString scope;       // what the photos were narrowed to ("All photos", "Camera: X-T5; 2019-2024")
    QString date;        // when the report was made, already written
    QString program;     // "Sillage 0.15.0-beta.1"
    QString pageFormat;  // "Page %1 of %2"
};

// The profile as an A4 PDF: a title band, then each part with its charts, a footer with the page number. The colours are
// fixed (a light page, one blue), whatever the theme of the window. Returns the number of pages, 0 when the file could not
// be written (`error` then says why).
int writeProfilePdf(const QString& path, const ReportInfo& info, const QVector<ReportBlock>& blocks, QString* error = nullptr);

}  // namespace sillage::app

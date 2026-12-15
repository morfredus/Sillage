// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
// The PDF of the profile: a real file, with pages, whatever the amount of content.
#include <QApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "ProfileReport.h"
#include "check.h"

using namespace sillage::app;

int main(int argc, char** argv) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QTemporaryDir dir;
    CHECK(dir.isValid());

    ReportInfo info;
    info.title = QStringLiteral("Profile");
    info.catalog = QStringLiteral("My catalog");
    info.scope = QStringLiteral("All the photos of the catalog");
    info.date = QStringLiteral("15 December 2026");
    info.program = QStringLiteral("Sillage test");
    info.pageFormat = QStringLiteral("Page %1 of %2");

    QVector<ReportBlock> few = {{ReportBlock::Kind::Heading, QStringLiteral("Rhythm"), {}},
                                {ReportBlock::Kind::Text, QStringLiteral("<b>12 shots</b> analysed."), {}},
                                {ReportBlock::Kind::Chart, QString(), {{QStringLiteral("2023"), 5}, {QStringLiteral("2024"), 7}}},
                                {ReportBlock::Kind::Note, QStringLiteral("Counted on 12 shots."), {}}};
    const QString small = dir.filePath(QStringLiteral("small.pdf"));
    QString error;
    CHECK_EQ(writeProfilePdf(small, info, few, &error), 1);
    QFile f(small);
    CHECK(f.open(QIODevice::ReadOnly));
    CHECK(f.read(5) == "%PDF-");
    CHECK(f.size() > 1000);

    // A long profile runs over several pages, each with its footer.
    QVector<ReportBlock> many;
    for (int section = 0; section < 12; ++section) {
        many.append({ReportBlock::Kind::Heading, QStringLiteral("Section %1").arg(section), {}});
        QVector<Bar> bars;
        for (int i = 0; i < 12; ++i) bars.append({QStringLiteral("Value %1").arg(i), 100 - i * 7});
        many.append({ReportBlock::Kind::Chart, QString(), bars});
        many.append({ReportBlock::Kind::Text, QStringLiteral("Some words about the section. ").repeated(12), {}});
    }
    const QString big = dir.filePath(QStringLiteral("big.pdf"));
    CHECK(writeProfilePdf(big, info, many, &error) >= 3);

    // To look at the page: SILLAGE_REPORT_OUT=file.pdf keeps one.
    if (const QByteArray out = qgetenv("SILLAGE_REPORT_OUT"); !out.isEmpty()) writeProfilePdf(QString::fromLocal8Bit(out), info, many, &error);

    // A path that cannot be written is told, not a crash.
    CHECK_EQ(writeProfilePdf(dir.filePath(QStringLiteral("no/such/folder/x.pdf")), info, few, &error), 0);
    return TEST_RESULT();
}

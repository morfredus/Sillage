// SPDX-License-Identifier: GPL-3.0-only OR LicenseRef-sillage-Commercial
#include "CsvTable.h"

#include <QLocale>
#include <QMetaType>
#include <QSettings>

namespace sillage::app {

namespace {

const QString kKey = QStringLiteral("csvFormat");

QString quoted(QString text, QChar separator) {
    // A spreadsheet runs a text that starts like a formula; a "-" or "+" before a digit is only a number.
    if (!text.isEmpty()) {
        const QChar first = text[0], second = text.size() > 1 ? text[1] : QChar();
        if (first == QLatin1Char('=') || first == QLatin1Char('@') || ((first == QLatin1Char('+') || first == QLatin1Char('-')) && second.isLetter()))
            text.prepend(QLatin1Char('\''));
    }
    if (text.contains(separator) || text.contains(QLatin1Char('"')) || text.contains(QLatin1Char('\n')) || text.contains(QLatin1Char('\r')))
        return QLatin1Char('"') + text.replace(QLatin1Char('"'), QStringLiteral("\"\"")) + QLatin1Char('"');
    return text;
}

QString cell(const QVariant& value, CsvFormat format, QChar separator) {
    if (!value.isValid() || value.isNull()) return QString();
    const int type = value.metaType().id();
    if (type == QMetaType::Double || type == QMetaType::Float) {
        QString number = QString::number(value.toDouble(), 'g', 12);
        if (format == CsvFormat::French) number.replace(QLatin1Char('.'), QLatin1Char(','));
        return number;
    }
    if (type == QMetaType::Int || type == QMetaType::LongLong || type == QMetaType::UInt || type == QMetaType::ULongLong)
        return QString::number(value.toLongLong());
    return quoted(value.toString(), separator);
}

}  // namespace

CsvFormat csvFormat() {
    const QString saved = QSettings().value(kKey).toString();
    if (saved == QLatin1String("french")) return CsvFormat::French;
    if (saved == QLatin1String("international")) return CsvFormat::International;
    return QLocale().decimalPoint() == QLatin1Char(',') ? CsvFormat::French : CsvFormat::International;
}

void setCsvFormat(CsvFormat format) {
    QSettings().setValue(kKey, format == CsvFormat::French ? QStringLiteral("french") : QStringLiteral("international"));
}

QByteArray csvBytes(const CsvTable& table, CsvFormat format) {
    const QChar separator = format == CsvFormat::French ? QLatin1Char(';') : QLatin1Char(',');
    QString out;
    for (const QVariantList& row : table) {
        for (int i = 0; i < row.size(); ++i) {
            if (i > 0) out += separator;
            out += cell(row[i], format, separator);
        }
        out += QStringLiteral("\r\n");
    }
    QByteArray bytes = out.toUtf8();
    if (format == CsvFormat::French) bytes.prepend("\xEF\xBB\xBF");
    return bytes;
}

}  // namespace sillage::app

#pragma once

// Conversions between Qt types and their SQLite storage format.
// Only used inside the data layer: repositories expose domain types.
//
// Storage formats:
//   QString    TEXT, UTF-8
//   QUuid      TEXT, lowercase without braces ("0192f0c4-...")
//   QDate      TEXT, ISO 8601 ("2026-11-14")
//   QDateTime  TEXT, ISO 8601 in UTC with milliseconds ("2026-11-14T17:30:00.000Z")
// SQL NULL reads back as a null QString, null QUuid or invalid date.

#include <QDate>
#include <QDateTime>
#include <QString>
#include <QUuid>

#include <SQLiteCpp/Column.h>
#include <string>

namespace notamed::data::sql {

inline std::string toSql(const QString& value)
{
    return value.toStdString();
}

inline std::string toSql(const QUuid& value)
{
    return value.toString(QUuid::WithoutBraces).toStdString();
}

inline std::string toSql(const QDate& value)
{
    return value.toString(Qt::ISODate).toStdString();
}

inline std::string toSql(const QDateTime& value)
{
    return value.toUTC().toString(Qt::ISODateWithMs).toStdString();
}

inline QString toQString(const SQLite::Column& column)
{
    if (column.isNull()) {
        return {};
    }
    // SQLite requires reading the text before its byte length.
    const char* text = column.getText();
    const int bytes = column.getBytes();
    return QString::fromUtf8(text, bytes);
}

inline QUuid toUuid(const SQLite::Column& column)
{
    return QUuid::fromString(toQString(column));
}

inline QDate toDate(const SQLite::Column& column)
{
    return QDate::fromString(toQString(column), Qt::ISODate);
}

inline QDateTime toDateTime(const SQLite::Column& column)
{
    return QDateTime::fromString(toQString(column), Qt::ISODateWithMs);
}

} // namespace notamed::data::sql

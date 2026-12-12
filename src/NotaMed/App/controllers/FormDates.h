#pragma once

#include <QDate>
#include <QString>

// Dates in forms are typed and shown as DD/MM/YYYY (see DateField.qml).
namespace notamed::app {

// "05/01/2026", or "" for an invalid date.
[[nodiscard]] inline QString formDate(const QDate& date)
{
    return date.isValid() ? date.toString(u"dd/MM/yyyy") : QString();
}

// Accepts "5/1/2026" as well as "05/01/2026"; an invalid date otherwise.
[[nodiscard]] inline QDate parseFormDate(const QString& text)
{
    return QDate::fromString(text.trimmed(), u"d/M/yyyy");
}

} // namespace notamed::app

#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>

#include <stdexcept>
#include <vector>

namespace notamed::import {

class CsvError : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

// A CSV file read whole: a header row, then the data rows. Rows are as wide as the header
// (short ones are padded with empty cells).
struct CsvTable
{
    QStringList header;
    std::vector<QStringList> rows;

    // The column named `name` (case-insensitive); -1 when there is none.
    [[nodiscard]] int column(const QString& name) const;
};

// UTF-8, comma-separated, RFC 4180 quotes (doubled quote inside, newlines allowed), with
// or without a BOM, LF or CRLF. Blank lines are skipped. A quote inside an unquoted cell is
// plain text. Throws CsvError on text that is not UTF-8, an unterminated quote or an empty
// file.
[[nodiscard]] CsvTable parseCsv(const QByteArray& data);

} // namespace notamed::import

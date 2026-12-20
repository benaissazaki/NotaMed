#include "Csv.h"

#include <QStringDecoder>

namespace notamed::import {

int CsvTable::column(const QString& name) const
{
    for (qsizetype i = 0; i < header.size(); ++i) {
        if (header[i].compare(name, Qt::CaseInsensitive) == 0) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

CsvTable parseCsv(const QByteArray& data)
{
    // Strict: a file saved as ANSI (Excel's plain "CSV") must not come out as U+FFFD.
    QStringDecoder decoder(QStringConverter::Utf8, QStringConverter::Flag::Stateless);
    QString text = decoder(data);
    if (decoder.hasError()) {
        throw CsvError("It is not UTF-8 text: save it as \"CSV UTF-8\"");
    }
    if (text.startsWith(QChar(0xFEFF))) {
        text.remove(0, 1);
    }

    std::vector<QStringList> records;
    QStringList record;
    QString cell;
    bool quoted = false;
    bool wasQuoted = false; // the cell had quotes: an empty one still counts as a cell

    const auto endCell = [&] {
        record.push_back(cell);
        cell.clear();
        wasQuoted = false;
    };
    const auto endRecord = [&] {
        if (!record.isEmpty() || !cell.isEmpty() || wasQuoted) {
            endCell();
            if (!(record.size() == 1 && record.front().isEmpty())) {
                records.push_back(record);
            }
        }
        record.clear();
    };

    for (qsizetype i = 0; i < text.size(); ++i) {
        const QChar c = text[i];
        if (quoted) {
            if (c == u'"' && i + 1 < text.size() && text[i + 1] == u'"') {
                cell += u'"';
                ++i;
            } else if (c == u'"') {
                quoted = false;
            } else {
                cell += c;
            }
        } else if (c == u'"' && cell.isEmpty() && !wasQuoted) {
            quoted = true; // a quote opens a quoted cell only at its start: elsewhere it is text
            wasQuoted = true;
        } else if (c == u',') {
            endCell();
        } else if (c == u'\n') {
            endRecord();
        } else if (c != u'\r') {
            cell += c;
        }
    }
    if (quoted) {
        throw CsvError("A quoted cell is not closed");
    }
    endRecord();

    if (records.empty()) {
        throw CsvError("The file is empty");
    }
    CsvTable table;
    table.header = records.front();
    for (QString& name : table.header) {
        name = name.trimmed();
    }
    for (std::size_t i = 1; i < records.size(); ++i) {
        QStringList row = records[i];
        while (row.size() < table.header.size()) {
            row.push_back({});
        }
        table.rows.push_back(row);
    }
    return table;
}

} // namespace notamed::import

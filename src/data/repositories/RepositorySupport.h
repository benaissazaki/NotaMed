#pragma once

// Internal helpers shared by repositories. Not part of the data layer's interface.

#include "data/DataError.h"
#include "data/SqlConversions.h"

#include <QStringList>

#include <SQLiteCpp/Exception.h>
#include <SQLiteCpp/Statement.h>
#include <string>
#include <utility>

namespace notamed::data::detail {

// Runs f, converting SQLite exceptions into DataError.
template <typename F>
decltype(auto) guarded(F&& f)
{
    try {
        return std::forward<F>(f)();
    } catch (const SQLite::Exception& e) {
        throw DataError(e.what());
    }
}

// Binds a string, or NULL when it is empty.
inline void bindOptional(SQLite::Statement& statement, int index, const QString& value)
{
    if (value.isEmpty()) {
        statement.bind(index);
    } else {
        statement.bind(index, sql::toSql(value));
    }
}

// Binds a date, or NULL when it is invalid.
inline void bindOptional(SQLite::Statement& statement, int index, const QDate& value)
{
    if (value.isValid()) {
        statement.bind(index, sql::toSql(value));
    } else {
        statement.bind(index);
    }
}

// "WHERE" clause keeping the rows whose search_text holds every word, "" for no words.
// Bind the words with bindWords(). instr() rather than LIKE: no wildcard to escape.
inline std::string searchCondition(const QStringList& words)
{
    std::string condition;
    for (qsizetype i = 0; i < words.size(); ++i) {
        condition += i == 0 ? " WHERE " : " AND ";
        condition += "instr(search_text, ?) > 0";
    }
    return condition;
}

// Binds the words of searchCondition(), from parameter 1.
inline void bindWords(SQLite::Statement& statement, const QStringList& words)
{
    for (qsizetype i = 0; i < words.size(); ++i) {
        statement.bind(static_cast<int>(i) + 1, sql::toSql(words.at(i)));
    }
}

} // namespace notamed::data::detail

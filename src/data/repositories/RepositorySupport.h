#pragma once

// Internal helpers shared by repositories. Not part of the data layer's interface.

#include "data/DataError.h"
#include "data/SqlConversions.h"

#include <SQLiteCpp/Exception.h>
#include <SQLiteCpp/Statement.h>
#include <string>
#include <utility>

namespace cabinet::data::detail {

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

} // namespace cabinet::data::detail

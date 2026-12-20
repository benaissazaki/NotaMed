#pragma once

// Internal helpers shared by repositories. Not part of the data layer's interface.

#include "data/DataError.h"
#include "data/SqlConversions.h"

#include <QStringList>

#include <SQLiteCpp/Database.h>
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

// All or nothing, alone or inside a bigger transaction: a SAVEPOINT, which starts a
// transaction when none is open and nests in one that is. Without commit(), the destructor
// undoes what was written since.
class Savepoint
{
public:
    explicit Savepoint(SQLite::Database& db)
        : m_db(db)
    {
        m_db.exec("SAVEPOINT notamed");
    }
    Savepoint(const Savepoint&) = delete;
    Savepoint& operator=(const Savepoint&) = delete;
    ~Savepoint()
    {
        if (!m_done) {
            try {
                m_db.exec("ROLLBACK TO notamed");
                m_db.exec("RELEASE notamed");
            } catch (...) { // the error that got us here is the one to report
            }
        }
    }

    void commit()
    {
        m_db.exec("RELEASE notamed");
        m_done = true;
    }

private:
    SQLite::Database& m_db;
    bool m_done = false;
};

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

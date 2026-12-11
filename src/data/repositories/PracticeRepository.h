#pragma once

#include "core/domain/Practice.h"

namespace SQLite {
class Database;
}

namespace cabinet::data {

// Stores the practice's details. Errors are DataError.
class PracticeRepository
{
public:
    explicit PracticeRepository(SQLite::Database& db);

    // The details saved, or the defaults before the first save.
    [[nodiscard]] core::Practice get() const;
    // Returns the details as stored.
    core::Practice save(const core::Practice& input);

private:
    SQLite::Database& m_db;
};

} // namespace cabinet::data

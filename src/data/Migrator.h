#pragma once

#include <QString>

#include <stdexcept>
#include <string>
#include <vector>

namespace SQLite {
class Database;
}

namespace cabinet::data {

struct Migration
{
    int version = 0;
    QString name;
    std::string sql;
};

class MigrationError : public std::runtime_error
{
public:
    using std::runtime_error::runtime_error;
};

// The database was used by a more recent version of the application.
class DatabaseTooNewError : public MigrationError
{
public:
    using MigrationError::MigrationError;
};

// Applies numbered SQL migrations, tracking progress in PRAGMA user_version.
//
// Each pending migration runs in its own transaction together with the version
// bump, so a failing migration leaves the database at the previous version.
// Scripts may contain several statements, including triggers.
class Migrator
{
public:
    static constexpr auto kDefaultDirectory = ":/cabinet/migrations";

    explicit Migrator(SQLite::Database& db);

    // Loads "<number>_<name>.sql" files from a directory (embedded resources by default),
    // sorted by number. Throws MigrationError on a missing directory, an invalid file
    // name or a duplicate number.
    [[nodiscard]] static std::vector<Migration>
    loadFromDirectory(const QString& directory = QString::fromLatin1(kDefaultDirectory));

    [[nodiscard]] int currentVersion() const;

    // Applies migrations newer than the current version. Returns how many were applied.
    // Throws DatabaseTooNewError if the database is newer than the newest migration, and
    // MigrationError if a migration fails.
    int migrate(std::vector<Migration> migrations);

private:
    SQLite::Database& m_db;
};

} // namespace cabinet::data

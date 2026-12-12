#pragma once

#include <QString>

#include <SQLiteCpp/Database.h>

namespace cabinet::data {

// How a database is doing, for support.
struct DatabaseState
{
    QString problem; // what is damaged; empty when intact, and then:
    int version = 0; // its last migration
    int patients = 0;
    int consultations = 0;
    int medications = 0;
};

// Owns one SQLite connection, configured for the application.
//
// A connection must only be used from the thread that created it.
// Errors are reported as SQLite::Exception.
class Database
{
public:
    static constexpr int kBusyTimeoutMs = 5000;

    // Opens (or creates) the database file. Pass inMemory() for a throwaway database.
    explicit Database(const QString& filePath);

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    [[nodiscard]] SQLite::Database& connection() noexcept { return m_db; }
    [[nodiscard]] const SQLite::Database& connection() const noexcept { return m_db; }

    // Writes a consistent copy of the whole database to filePath, while it stays in use.
    void backupTo(const QString& filePath);
    // Replaces the whole database with the one in filePath, in one step: on any failure it
    // stays as it was. Nothing else may be using the database meanwhile.
    void restoreFrom(const QString& filePath);

    // Reads the whole database through. Never throws.
    [[nodiscard]] DatabaseState state();

    // Location of the database file in the user's application data directory.
    // Requires QCoreApplication's organization/application names to be set.
    [[nodiscard]] static QString defaultFilePath();

    [[nodiscard]] static QString inMemory() { return QStringLiteral(":memory:"); }

private:
    SQLite::Database m_db;
};

} // namespace cabinet::data

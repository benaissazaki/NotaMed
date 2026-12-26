#pragma once

#include "data/Encryption.h"

#include <QString>

#include <SQLiteCpp/Database.h>
#include <optional>

namespace notamed::data {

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
    // Opens (or creates) an encrypted one.
    Database(const QString& filePath, Encryption encryption);

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    [[nodiscard]] SQLite::Database& connection() noexcept { return m_db; }
    [[nodiscard]] const SQLite::Database& connection() const noexcept { return m_db; }

    // --- Encryption. The locked key is in a file next to the database.

    // Whether the database in `filePath` needs a key: unlock the lock in its keyFilePath() first.
    [[nodiscard]] static bool isEncrypted(const QString& filePath);
    [[nodiscard]] static QString keyFilePath(const QString& filePath);
    [[nodiscard]] QString filePath() const { return m_filePath; }

    [[nodiscard]] const std::optional<Encryption>& encryption() const { return m_encryption; }
    // Turn encryption on, or off, for a database that is a file. The work is done on a copy, which
    // replaces the database in one step once checked: on any failure it stays as it was.
    // Nothing else may be using the database meanwhile. Throws EncryptionError.
    void encrypt(const Encryption& encryption);
    void decrypt();
    // Changes the password. Throws EncryptionError: the earlier one stays.
    void changePassword(const QString& password);

    // Writes a consistent copy of the whole database to filePath, while it stays in use.
    // Encrypted with the same key if it is.
    void backupTo(const QString& filePath);
    // Replaces the whole database with the one in filePath, in one step: on any failure it
    // stays as it was. That one must be plain, or encrypted with the same key. Nothing else may be
    // using the database meanwhile.
    void restoreFrom(const QString& filePath);

    // Reads the whole database through. Never throws.
    [[nodiscard]] DatabaseState state();

    // Location of the database file in the user's application data directory.
    // Requires QCoreApplication's organization/application names to be set.
    [[nodiscard]] static QString defaultFilePath();

    [[nodiscard]] static QString inMemory() { return QStringLiteral(":memory:"); }

private:
    [[nodiscard]] std::optional<EncryptionKey> key() const;
    // Removes the copy that a computer stopped while converting left: it may be in clear.
    void removeConversion() const;
    // Sets up the connection for the application.
    void configure();
    // Opens the file again after it was closed to be replaced. Ends the program if it cannot.
    void reopen(const std::optional<EncryptionKey>& key);
    // Replaces the file with a copy encrypted with `key`, or plain.
    void convert(const std::optional<EncryptionKey>& key);

    QString m_filePath;
    std::optional<Encryption> m_encryption;
    SQLite::Database m_db;
};

} // namespace notamed::data

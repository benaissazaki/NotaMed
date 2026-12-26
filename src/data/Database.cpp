#include "data/Database.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QThread>

#include <SQLiteCpp/Statement.h>
#include <filesystem>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>

namespace notamed::data {

namespace {

// Not a constant: SQLiteCpp sets its flags at startup, maybe after this file.
int openFlags()
{
    return SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE | SQLite::OPEN_URI;
}

// How many rows each table has.
std::map<std::string, std::int64_t> rowCounts(SQLite::Database& db)
{
    std::map<std::string, std::int64_t> counts;
    SQLite::Statement tables(db, "SELECT name FROM sqlite_schema WHERE type = 'table'");
    while (tables.executeStep()) {
        const std::string name = tables.getColumn(0).getString();
        counts[name] = db.execAndGet("SELECT count(*) FROM \"" + name + "\"").getInt64();
    }
    return counts;
}

} // namespace

Database::Database(const QString& filePath)
    : m_filePath(filePath)
    , m_db(openFile(filePath, openFlags(), {}))
{
    removeConversion();
    configure();
}

Database::Database(const QString& filePath, Encryption encryption)
    : m_filePath(filePath)
    , m_encryption(std::move(encryption))
    , m_db(openFile(filePath, openFlags(), key()))
{
    removeConversion();
    configure();
}

std::optional<EncryptionKey> Database::key() const
{
    return m_encryption ? std::optional(m_encryption->key) : std::nullopt;
}

void Database::removeConversion() const
{
    for (const char* suffix : {"", "-journal", "-wal", "-shm"}) {
        QFile::remove(m_filePath + QStringLiteral(".convert") + QLatin1StringView(suffix));
    }
}

void Database::configure()
{
    m_db.setBusyTimeout(kBusyTimeoutMs);
    m_db.exec("PRAGMA foreign_keys = ON");
    m_db.exec("PRAGMA journal_mode = WAL");
    m_db.exec("PRAGMA synchronous = NORMAL");

    // PRAGMA foreign_keys silently does nothing if SQLite was built without them.
    if (m_db.execAndGet("PRAGMA foreign_keys").getInt() != 1) {
        throw std::runtime_error("SQLite foreign key support is not available");
    }
}

void Database::backupTo(const QString& filePath)
{
    SQLite::Database copy = openFile(filePath, openFlags(), key());
    copyDatabase(copy, m_db);
}

void Database::restoreFrom(const QString& filePath)
{
    SQLite::Database source = openFile(filePath, SQLite::OPEN_READONLY, key());
    copyDatabase(m_db, source);
}

bool Database::isEncrypted(const QString& filePath)
{
    return isEncryptedFile(filePath);
}

QString Database::keyFilePath(const QString& filePath)
{
    return filePath + QStringLiteral(".key");
}

void Database::encrypt(const Encryption& encryption)
{
    if (m_encryption) {
        throw EncryptionError("Already encrypted");
    }
    // First: an encrypted database without its key would be lost. Beside a plain one, the
    // file does nothing.
    encryption.lock.save(keyFilePath(m_filePath));
    try {
        convert(encryption.key);
    } catch (...) {
        QFile::remove(keyFilePath(m_filePath)); // the database is still plain
        throw;
    }
    m_encryption = encryption;
}

void Database::decrypt()
{
    if (!m_encryption) {
        return;
    }
    convert({});
    m_encryption.reset();
    QFile::remove(keyFilePath(m_filePath)); // last, and harmless if it stays
}

void Database::changePassword(const QString& password)
{
    if (!m_encryption) {
        throw EncryptionError("Not encrypted");
    }
    KeyLock lock = m_encryption->lock.withPassword(m_encryption->key, password);
    lock.save(keyFilePath(m_filePath));
    m_encryption->lock = std::move(lock);
}

void Database::reopen(const std::optional<EncryptionKey>& key)
{
    for (int tries = 5;; --tries) {
        try {
            m_db = openFile(m_filePath, openFlags(), key);
            configure();
            return;
        } catch (const std::exception& e) {
            if (tries == 0) {
                // The data is safe in its file. Going on without it would show an empty
                // application, and back that up.
                qFatal("Cannot open the database again: %s", e.what());
            }
            QThread::msleep(300); // an antivirus may be reading the new file
        }
    }
}

void Database::convert(const std::optional<EncryptionKey>& newKey)
{
    if (m_filePath == inMemory()) {
        throw EncryptionError("The database is not a file");
    }
    const QString copyPath = m_filePath + QStringLiteral(".convert");
    removeConversion();
    try {
        if (newKey && !m_encryption) {
            encryptInto(m_db, copyPath, *newKey);
        } else {
            backupTo(copyPath);
            changeFileKey(copyPath, key(), newKey);
        }
        {
            SQLite::Database copy = openFile(copyPath, SQLite::OPEN_READONLY, newKey);
            if (rowCounts(copy) != rowCounts(m_db)) {
                throw EncryptionError("The converted copy is not complete");
            }
        }

        // The file is closed to be replaced, and opened again. `m_db` stays the same object:
        // the repositories refer to it.
        m_db = openFile(inMemory(), openFlags(), {});
        std::optional<EncryptionKey> current = key();
        try {
            // Closing empties it into the database, unless another program has it open too.
            if (QFileInfo(m_filePath + QStringLiteral("-wal")).size() > 0) {
                throw EncryptionError("The database is in use");
            }
            std::filesystem::rename(QFileInfo(copyPath).filesystemFilePath(),
                                    QFileInfo(m_filePath).filesystemFilePath());
            current = newKey;
        } catch (...) {
            reopen(current);
            throw;
        }
        reopen(current);
    } catch (const EncryptionError&) {
        removeConversion();
        throw;
    } catch (const std::exception& e) {
        removeConversion();
        throw EncryptionError(e.what());
    }
}

DatabaseState Database::state()
{
    DatabaseState state;
    try {
        const std::string check = m_db.execAndGet("PRAGMA quick_check(1)").getString();
        if (check != "ok") {
            state.problem = QString::fromStdString(check);
            return state;
        }
        state.version = m_db.execAndGet("PRAGMA user_version").getInt();
        state.patients = m_db.execAndGet("SELECT count(*) FROM patient").getInt();
        state.consultations = m_db.execAndGet("SELECT count(*) FROM consultation").getInt();
        state.medications = m_db.execAndGet("SELECT count(*) FROM medication").getInt();
    } catch (const SQLite::Exception& e) {
        state.problem = QString::fromUtf8(e.what());
    }
    return state;
}

QString Database::defaultFilePath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return QDir(dir).filePath(QStringLiteral("notamed.sqlite"));
}

} // namespace notamed::data

#include "data/Database.h"

#include <QDir>
#include <QStandardPaths>

#include <stdexcept>

namespace cabinet::data {

Database::Database(const QString& filePath)
    : m_db(filePath.toStdString(), SQLite::OPEN_READWRITE | SQLite::OPEN_CREATE, kBusyTimeoutMs)
{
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
    m_db.backup(filePath.toStdString().c_str(), SQLite::Database::Save);
}

void Database::restoreFrom(const QString& filePath)
{
    m_db.backup(filePath.toStdString().c_str(), SQLite::Database::Load);
}

QString Database::defaultFilePath()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    return QDir(dir).filePath(QStringLiteral("cabinet.sqlite"));
}

} // namespace cabinet::data

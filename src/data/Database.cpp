#include "data/Database.h"

#include <QDir>
#include <QStandardPaths>

#include <stdexcept>

namespace notamed::data {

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

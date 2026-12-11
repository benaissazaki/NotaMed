#include "data/Backups.h"

#include "data/Database.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <SQLiteCpp/Database.h>
#include <SQLiteCpp/Statement.h>
#include <SQLiteCpp/Transaction.h>
#include <string>

namespace cabinet::data {

namespace {

constexpr auto kApplication = "cabinet";

// Writes the backup into `path`: the database, then what marks it as a backup, then the
// images. Checks the result. Throws on any failure.
void writeCopy(Database& db, const QString& imagesDir, const QString& path, const QDateTime& now)
{
    db.backupTo(path); // a consistent copy, while the database stays in use
    SQLite::Database copy(path.toStdString(), SQLite::OPEN_READWRITE);
    copy.exec("PRAGMA journal_mode = DELETE"); // one file: no -wal beside it

    SQLite::Transaction transaction(copy);
    copy.exec("CREATE TABLE backup_info (key TEXT PRIMARY KEY NOT NULL, value TEXT NOT NULL)"
              " STRICT");
    SQLite::Statement info(copy, "INSERT INTO backup_info (key, value) VALUES (?, ?)");
    for (const auto& [key, value] :
         {std::pair<std::string, std::string>{"application", kApplication},
          {"created_at", now.toString(Qt::ISODate).toStdString()}}) {
        info.bind(1, key);
        info.bind(2, value);
        info.exec();
        info.reset();
    }

    copy.exec("CREATE TABLE backup_image (name TEXT PRIMARY KEY NOT NULL, data BLOB NOT NULL)"
              " STRICT");
    SQLite::Statement image(copy, "INSERT INTO backup_image (name, data) VALUES (?, ?)");
    for (const QFileInfo& file : QDir(imagesDir).entryInfoList(QDir::Files)) {
        QFile source(file.filePath());
        if (!source.open(QIODevice::ReadOnly)) {
            throw BackupError("Cannot read " + file.filePath().toStdString());
        }
        const QByteArray data = source.readAll();
        image.bind(1, file.fileName().toStdString());
        image.bind(2, data.constData(), static_cast<int>(data.size()));
        image.exec();
        image.reset();
    }
    transaction.commit();

    // An unchecked backup is not a backup: read it back through.
    if (copy.execAndGet("PRAGMA quick_check").getString() != "ok") {
        throw BackupError("The copy is damaged");
    }
}

// Puts `part` in the place of `filePath`. An earlier file there is set aside first, and
// only removed once the new one is in place: there is always one whole backup.
void replaceWith(const QString& part, const QString& filePath)
{
    const QString previous = filePath + QStringLiteral(".old");
    if (QFile::exists(filePath)) {
        QFile::remove(previous); // stale: filePath is the good copy
        if (!QFile::rename(filePath, previous)) {
            throw BackupError("Cannot replace " + filePath.toStdString());
        }
    }
    // Only `previous` is left if a write stopped half way: it stays until this one is in place.
    if (!QFile::rename(part, filePath)) {
        QFile::rename(previous, filePath);
        throw BackupError("Cannot write " + filePath.toStdString());
    }
    QFile::remove(previous);
}

} // namespace

void writeBackup(Database& db, const QString& imagesDir, const QString& filePath,
                 const QDateTime& now)
{
    if (!QDir().mkpath(QFileInfo(filePath).absolutePath())) {
        throw BackupError("Cannot create the folder of " + filePath.toStdString());
    }
    const QString part = filePath + QStringLiteral(".part");
    QFile::remove(part);
    try {
        writeCopy(db, imagesDir, part, now);
        replaceWith(part, filePath);
    } catch (const std::exception& e) {
        QFile::remove(part);
        throw BackupError(e.what());
    }
}

} // namespace cabinet::data

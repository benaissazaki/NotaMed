#include "data/Backups.h"

#include "data/Database.h"
#include "data/Migrator.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <SQLiteCpp/Database.h>
#include <SQLiteCpp/Statement.h>
#include <SQLiteCpp/Transaction.h>
#include <algorithm>
#include <set>
#include <stdexcept>
#include <string>

namespace notamed::data {

namespace {

constexpr auto kApplication = "notamed";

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
            throw BackupError(BackupError::Reason::CannotWrite,
                              "Cannot read " + file.filePath().toStdString());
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
        throw BackupError(BackupError::Reason::CannotWrite, "The copy is damaged");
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
            throw BackupError(BackupError::Reason::CannotWrite,
                              "Cannot replace " + filePath.toStdString());
        }
    }
    // Only `previous` is left if a write stopped half way: it stays until this one is in place.
    if (!QFile::rename(part, filePath)) {
        QFile::rename(previous, filePath);
        throw BackupError(BackupError::Reason::CannotWrite,
                          "Cannot write " + filePath.toStdString());
    }
    QFile::remove(previous);
}

// Whether `db` was written by writeBackup().
bool isNotaMedBackup(SQLite::Database& db)
{
    try {
        return db.tableExists("backup_info") &&
               db.execAndGet("SELECT value FROM backup_info WHERE key = 'application'")
                       .getString() == kApplication;
    } catch (const SQLite::Exception&) {
        return false; // not a database at all
    }
}

// Reads `db` as a backup that this version can restore, and returns what it holds.
// Throws BackupError: not a backup, damaged, or made by a newer version.
BackupInfo check(SQLite::Database& db, int newestVersion)
{
    if (!isNotaMedBackup(db)) {
        throw BackupError(BackupError::Reason::NotABackup, "Not a NotaMed backup");
    }
    try {
        if (db.execAndGet("PRAGMA quick_check").getString() != "ok") {
            throw BackupError(BackupError::Reason::Damaged, "The backup is damaged");
        }
        if (Migrator(db).currentVersion() > newestVersion) {
            throw BackupError(BackupError::Reason::TooNew, "Made by a newer version");
        }
        BackupInfo info;
        info.createdAt = QDateTime::fromString(
            QString::fromStdString(
                db.execAndGet("SELECT value FROM backup_info WHERE key = 'created_at'")
                    .getString()),
            Qt::ISODate);
        if (!info.createdAt.isValid()) {
            throw BackupError(BackupError::Reason::Damaged, "The backup has no valid date");
        }
        // An older backup may not have every table.
        const auto rows = [&db](const char* table) {
            return db.tableExists(table)
                       ? db.execAndGet(std::string("SELECT count(*) FROM ") + table).getInt()
                       : 0;
        };
        info.patients = rows("patient");
        info.consultations = rows("consultation");
        return info;
    } catch (const SQLite::Exception& e) { // cannot be read through
        throw BackupError(BackupError::Reason::Damaged, e.what());
    }
}

// Checks that `copy` is a NotaMed backup that can be restored, and brings it up to date.
void prepare(SQLite::Database& copy)
{
    const std::vector<Migration> migrations = Migrator::loadFromDirectory();
    (void)check(copy, migrations.back().version);
    try {
        copy.exec("PRAGMA foreign_keys = ON"); // as the application migrates
        Migrator(copy).migrate(migrations);
    } catch (const std::exception& e) { // cannot be brought up to date
        throw BackupError(BackupError::Reason::Damaged, e.what());
    }
}

// Writes the images stored in `copy` that are missing from `imagesDir`, then removes what
// marks it as a backup: a plain database is left.
void unpack(SQLite::Database& copy, const QString& imagesDir)
{
    if (!QDir().mkpath(imagesDir)) {
        throw BackupError(BackupError::Reason::CannotWrite,
                          "Cannot create " + imagesDir.toStdString());
    }
    SQLite::Statement images(copy, "SELECT name, data FROM backup_image");
    while (images.executeStep()) {
        // Only the name: a path in a crafted backup must not lead outside the folder.
        const QString name =
            QFileInfo(QString::fromStdString(images.getColumn(0).getString())).fileName();
        QFile file(QDir(imagesDir).filePath(name));
        if (file.exists()) {
            continue; // names are unique: the same image
        }
        const SQLite::Column data = images.getColumn(1);
        if (!file.open(QIODevice::WriteOnly) ||
            file.write(static_cast<const char*>(data.getBlob()), data.getBytes()) !=
                data.getBytes() ||
            !file.flush()) {
            file.remove();
            throw BackupError(BackupError::Reason::CannotWrite,
                              "Cannot write " + file.fileName().toStdString());
        }
        file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
    }
    images.reset();
    copy.exec("DROP TABLE backup_image");
    copy.exec("DROP TABLE backup_info");
}

// restoreBackup(), through the working copy `work`.
void restoreThrough(Database& db, const QString& backupFile, const QString& imagesDir,
                    const QString& work)
{
    if (!QDir().mkpath(QFileInfo(work).absolutePath()) || !QFile::copy(backupFile, work)) {
        throw BackupError(BackupError::Reason::CannotWrite, "Cannot copy the backup");
    }
    QFile::setPermissions(work, QFile::ReadOwner | QFile::WriteOwner);

    try {
        SQLite::Database copy(work.toStdString(), SQLite::OPEN_READWRITE);
        prepare(copy);
        unpack(copy, imagesDir);
    } catch (const SQLite::Exception& e) { // its images cannot be read
        throw BackupError(BackupError::Reason::Damaged, e.what());
    } // closed before it is loaded

    try {
        db.restoreFrom(work);
    } catch (const std::exception& e) {
        throw BackupError(BackupError::Reason::CannotWrite, e.what());
    }
}

} // namespace

void writeBackup(Database& db, const QString& imagesDir, const QString& filePath,
                 const QDateTime& now)
{
    if (!QDir().mkpath(QFileInfo(filePath).absolutePath())) {
        throw BackupError(BackupError::Reason::CannotWrite,
                          "Cannot create the folder of " + filePath.toStdString());
    }
    const QString part = filePath + QStringLiteral(".part");
    QFile::remove(part);
    try {
        writeCopy(db, imagesDir, part, now);
        replaceWith(part, filePath);
    } catch (const std::exception& e) {
        QFile::remove(part);
        throw BackupError(BackupError::Reason::CannotWrite, e.what());
    }
}

QString dailyBackupPath(const QString& folder, const QDate& day)
{
    return QDir(folder).filePath(
        QStringLiteral("Sauvegarde %1.notamed").arg(day.toString(Qt::ISODate)));
}

void keepFullerBackup(Database& db, const QString& filePath)
{
    BackupInfo info;
    try {
        info = inspectBackup(filePath);
    } catch (const BackupError&) {
        return; // none yet, or nothing that could be restored
    }
    if (info.patients <= db.connection().execAndGet("SELECT count(*) FROM patient").getInt()) {
        return;
    }
    const QString kept = QFileInfo(filePath).dir().filePath(
        QStringLiteral("Sauvegarde %1.notamed")
            .arg(info.createdAt.toString(QStringLiteral("yyyy-MM-dd HH-mm"))));
    if (!QFile::rename(filePath, kept)) {
        throw BackupError(BackupError::Reason::CannotWrite,
                          "Cannot rename " + filePath.toStdString());
    }
}

std::vector<DailyBackup> dailyBackups(const QString& folder)
{
    std::vector<DailyBackup> backups;
    const QDir dir(folder);
    for (const QString& name :
         dir.entryList({QStringLiteral("Sauvegarde *.notamed")}, QDir::Files)) {
        // Exactly "Sauvegarde YYYY-MM-DD.notamed".
        const QDate day = QDate::fromString(name.mid(11, 10), Qt::ISODate);
        if (day.isValid() && name == QFileInfo(dailyBackupPath(folder, day)).fileName()) {
            backups.push_back({.day = day, .path = dir.filePath(name)});
        }
    }
    std::ranges::sort(backups,
                      [](const DailyBackup& a, const DailyBackup& b) { return a.day > b.day; });
    return backups;
}

void pruneBackups(const QString& folder, const QDate& today, const Retention& retention)
{
    const auto daily = static_cast<std::size_t>(std::max(retention.daily, 1));
    const QDate oldestMonthly = today.addMonths(-std::max(retention.months, 0));
    std::set<std::pair<int, int>> monthsKept; // (year, month) with a backup kept
    const std::vector<DailyBackup> backups = dailyBackups(folder); // newest first
    for (std::size_t i = 0; i < backups.size(); ++i) {
        const DailyBackup& backup = backups.at(i);
        const std::pair month{backup.day.year(), backup.day.month()};
        const bool recent = i < daily;
        const bool newestOfItsMonth = backup.day >= oldestMonthly && !monthsKept.contains(month);
        if (recent || newestOfItsMonth) {
            monthsKept.insert(month);
        } else {
            QFile::remove(backup.path);
        }
    }
}

BackupInfo inspectBackup(const QString& filePath)
{
    if (!QFileInfo(filePath).isFile()) {
        throw BackupError(BackupError::Reason::NotABackup, "No such file");
    }
    try {
        SQLite::Database db(filePath.toStdString(), SQLite::OPEN_READONLY);
        return check(db, Migrator::loadFromDirectory().back().version);
    } catch (const SQLite::Exception& e) { // cannot even be opened
        throw BackupError(BackupError::Reason::NotABackup, e.what());
    }
}

void restoreBackup(Database& db, const QString& backupFile, const QString& imagesDir,
                   const QString& workDir)
{
    if (!QFileInfo(backupFile).isFile()) {
        throw BackupError(BackupError::Reason::NotABackup, "No such file");
    }
    // The backup itself is never changed: the work is done on a copy, removed in any case.
    const QString work = QDir(workDir).filePath(QStringLiteral("restore.part"));
    const auto removeWork = [&work] {
        QFile::remove(work);
        QFile::remove(work + QStringLiteral("-journal"));
    };
    removeWork();
    try {
        restoreThrough(db, backupFile, imagesDir, work);
    } catch (...) {
        removeWork();
        throw;
    }
    removeWork();
}

} // namespace notamed::data

#include "data/Backups.h"

#include "data/Database.h"
#include "data/Migrator.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QThread>
#include <QtEndian>

#include <SQLiteCpp/Database.h>
#include <SQLiteCpp/Statement.h>
#include <SQLiteCpp/Transaction.h>
#include <algorithm>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>

namespace notamed::data {

namespace {

constexpr auto kApplication = "notamed";

std::optional<EncryptionKey> keyOf(const Database& db)
{
    return db.encryption() ? std::optional(db.encryption()->key) : std::nullopt;
}

// --- Encrypted backups: kMagic, the length of the lock (4 bytes, big endian), the lock, then
// the SQLite file, encrypted.

constexpr QByteArrayView kMagic("NotaMed encrypted backup 1\n");
constexpr quint32 kMaxLockSize = 64 * 1024;
constexpr qint64 kChunk = 1024 * 1024;

// Reads the lock at the start of `file`, which is left where the SQLite file starts. Nothing when
// it is not an encrypted backup. Throws BackupError when it is a damaged one.
std::optional<KeyLock> readLock(QFile& file)
{
    if (file.read(kMagic.size()) != kMagic) {
        return std::nullopt;
    }
    const QByteArray length = file.read(sizeof(quint32));
    const quint32 size =
        length.size() == sizeof(quint32) ? qFromBigEndian<quint32>(length.constData()) : 0;
    std::optional<KeyLock> lock;
    if (size > 0 && size <= kMaxLockSize) {
        lock = KeyLock::fromJson(file.read(size));
    }
    if (!lock) {
        throw BackupError(BackupError::Reason::Damaged, "The lock of the backup is damaged");
    }
    return lock;
}

// The same for the file `path`; nothing when it cannot be opened.
std::optional<KeyLock> lockOf(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? readLock(file) : std::nullopt;
}

// Copies the rest of `from` to `to`. False when either fails.
bool copyRest(QFile& from, QFile& to)
{
    while (!from.atEnd()) {
        const QByteArray chunk = from.read(kChunk);
        if (chunk.isEmpty() || to.write(chunk) != chunk.size()) {
            return false;
        }
    }
    return to.flush() && from.error() == QFile::NoError;
}

// Writes the encrypted backup `path` from the encrypted SQLite file `database`, and reads it back.
void writeEncrypted(const QString& path, const KeyLock& lock, const QString& database)
{
    QFile source(database);
    QFile file(path);
    const QByteArray json = lock.toJson();
    QByteArray length(sizeof(quint32), Qt::Uninitialized);
    qToBigEndian(static_cast<quint32>(json.size()), length.data());
    const QByteArray start = kMagic.toByteArray() + length + json;
    if (!source.open(QIODevice::ReadOnly) || !file.open(QIODevice::WriteOnly) ||
        file.write(start) != start.size() || !copyRest(source, file) ||
        !syncToDisk(file)) { // a USB stick may be pulled out right after
        throw BackupError(BackupError::Reason::CannotWrite, "Cannot write the encrypted copy");
    }
    file.close();

    // An unchecked backup is not a backup: read it back through.
    source.seek(0);
    bool same = file.open(QIODevice::ReadOnly) && readLock(file) == lock &&
                file.size() - file.pos() == source.size();
    while (same && !source.atEnd()) {
        const QByteArray chunk = source.read(kChunk);
        same = !chunk.isEmpty() && file.read(chunk.size()) == chunk;
    }
    if (!same) {
        throw BackupError(BackupError::Reason::CannotWrite, "The copy is damaged");
    }
}

// Copies the SQLite file in the backup `backupFile` to `path`. Returns the key it needs: `key` if
// the backup is encrypted, else none. Throws BackupError, Locked when `key` is not the right one.
std::optional<EncryptionKey> extract(const QString& backupFile, const QString& path,
                                     const std::optional<EncryptionKey>& key)
{
    QFile source(backupFile);
    if (!source.open(QIODevice::ReadOnly)) {
        throw BackupError(BackupError::Reason::CannotWrite, "Cannot read the backup");
    }
    const std::optional<KeyLock> lock = readLock(source);
    if (!lock) {
        source.seek(0);
    } else if (!key || !lock->isFor(*key)) {
        throw BackupError(BackupError::Reason::Locked, "The backup needs its password");
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || !copyRest(source, file)) {
        throw BackupError(BackupError::Reason::CannotWrite, "Cannot copy the backup");
    }
    file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
    return lock ? key : std::nullopt;
}

// Writes the backup into `path`: the database, then what marks it as a backup, then the
// images. Checks the result. Throws on any failure.
void writeCopy(Database& db, const QString& imagesDir, const QString& path, const QDateTime& now)
{
    db.backupTo(path); // a consistent copy, while the database stays in use
    SQLite::Database copy = openFile(path, SQLite::OPEN_READWRITE, keyOf(db));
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
// `encrypted` when it was, and has been opened with its own key: then it is a backup for sure.
// Throws BackupError: not a backup, damaged, or made by a newer version.
BackupInfo check(SQLite::Database& db, int newestVersion, bool encrypted)
{
    if (!isNotaMedBackup(db)) {
        if (encrypted) {
            throw BackupError(BackupError::Reason::Damaged, "The backup is damaged");
        }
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

// Writes the SQLite file of the plain backup `backupFile` to `path`, encrypted with `key`: it is
// never copied in clear. The backup is checked first. Throws BackupError.
void encryptPlain(const QString& backupFile, const QString& path, const EncryptionKey& key)
{
    try {
        SQLite::Database source =
            openFile(backupFile, SQLite::OPEN_READONLY | SQLite::OPEN_URI, {});
        (void)check(source, Migrator::loadFromDirectory().back().version, false);
        encryptInto(source, path, key);
    } catch (const BackupError&) {
        throw;
    } catch (const std::exception& e) {
        throw BackupError(BackupError::Reason::CannotWrite, e.what());
    }
    QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner);
}

// Checks that `copy` is a NotaMed backup that can be restored, and brings it up to date.
void prepare(SQLite::Database& copy, bool encrypted)
{
    const std::vector<Migration> migrations = Migrator::loadFromDirectory();
    (void)check(copy, migrations.back().version, encrypted);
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
                    const QString& work, const std::optional<EncryptionKey>& key)
{
    if (!QDir().mkpath(QFileInfo(work).absolutePath())) {
        throw BackupError(BackupError::Reason::CannotWrite, "Cannot copy the backup");
    }
    const std::optional<EncryptionKey> databaseKey = keyOf(db);
    std::optional<EncryptionKey> workKey;
    if (databaseKey && !lockOf(backupFile)) {
        encryptPlain(backupFile, work, *databaseKey);
        workKey = databaseKey;
    } else {
        workKey = extract(backupFile, work, key ? key : databaseKey);
    }

    try {
        SQLite::Database copy = openFile(work, SQLite::OPEN_READWRITE, workKey);
        prepare(copy, workKey.has_value());
        unpack(copy, imagesDir);
    } catch (const SQLite::Exception& e) { // its images cannot be read
        throw BackupError(BackupError::Reason::Damaged, e.what());
    } // closed before it is loaded

    try {
        if (workKey != databaseKey) { // SQLite only copies between two alike
            changeFileKey(work, workKey, databaseKey);
        }
        db.restoreFrom(work);
    } catch (const std::exception& e) {
        throw BackupError(BackupError::Reason::CannotWrite, e.what());
    }
}

// The working copy of restoreBackup().
QString restoreFile(const QString& workDir)
{
    return QDir(workDir).filePath(QStringLiteral("restore.part"));
}

// The day, and the computer ("" for this one), of a daily backup:
// "Sauvegarde 2026-12-11.notamed", or "Sauvegarde 2026-12-11 1a2b3c4d.notamed".
QRegularExpressionMatch matchDaily(const QString& name)
{
    static const QRegularExpression daily(
        QStringLiteral(R"(\ASauvegarde (\d{4}-\d{2}-\d{2})(?: ([0-9a-f]{8}))?\.notamed\z)"));
    return daily.match(name);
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
        if (db.encryption()) {
            // Made on this computer first: SQLite's own temporary files stay off the USB stick.
            const QTemporaryDir staging;
            const QString copy = staging.filePath(QStringLiteral("backup.sqlite"));
            writeCopy(db, imagesDir, copy, now);
            writeEncrypted(part, db.encryption()->lock, copy);
        } else {
            writeCopy(db, imagesDir, part, now);
        }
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
        info = inspectBackup(filePath, keyOf(db));
    } catch (const BackupError& e) {
        if (e.reason() != BackupError::Reason::Locked) {
            return; // none yet, or nothing that could be restored
        }
        // Another computer's, on the same USB stick: in the place of its earlier one of that day.
        const QFileInfo file(filePath);
        const QByteArray keyId = lockOf(filePath).value().keyId();
        replaceWith(filePath,
                    file.dir().filePath(QStringLiteral("%1 %2.notamed")
                                            .arg(file.completeBaseName(),
                                                 QString::fromLatin1(keyId.toHex().first(8)))));
        return;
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
    const QDir dir(folder);
    std::map<QString, std::vector<DailyBackup>> computers;
    for (const QString& name : dir.entryList({QStringLiteral("*.notamed")}, QDir::Files)) {
        const QRegularExpressionMatch match = matchDaily(name);
        const QDate day = QDate::fromString(match.captured(1), Qt::ISODate);
        if (day.isValid()) {
            computers[match.captured(2)].push_back({.day = day, .path = dir.filePath(name)});
        }
    }
    for (auto& [computer, backups] : computers) {
        std::ranges::sort(backups, std::ranges::greater(), &DailyBackup::day); // newest first
        std::set<std::pair<int, int>> monthsKept; // (year, month) with a backup kept
        for (std::size_t i = 0; i < backups.size(); ++i) {
            const DailyBackup& backup = backups.at(i);
            const std::pair month{backup.day.year(), backup.day.month()};
            const bool recent = i < daily;
            const bool newestOfItsMonth =
                backup.day >= oldestMonthly && !monthsKept.contains(month);
            if (recent || newestOfItsMonth) {
                monthsKept.insert(month);
            } else {
                QFile::remove(backup.path);
            }
        }
    }
    // Not today's: another computer may be writing it.
    for (const QFileInfo& part :
         dir.entryInfoList({QStringLiteral("Sauvegarde *.notamed.part")}, QDir::Files)) {
        if (part.lastModified().date() < today) {
            QFile::remove(part.filePath());
        }
    }
}

std::optional<KeyLock> backupLock(const QString& filePath)
{
    try {
        return lockOf(filePath);
    } catch (const BackupError&) {
        return std::nullopt; // damaged
    }
}

std::vector<KeyLock> backupLocks(const QStringList& folders)
{
    struct Backup
    {
        QDate day; // of its name first: copying the file changes its time
        QDateTime modified;
        QString path;
    };
    std::vector<Backup> backups;
    for (const QString& folder : folders) {
        for (const QFileInfo& file :
             QDir(folder).entryInfoList({QStringLiteral("*.notamed")}, QDir::Files)) {
            const QDate day =
                QDate::fromString(matchDaily(file.fileName()).captured(1), Qt::ISODate);
            backups.push_back({.day = day.isValid() ? day : file.lastModified().date(),
                               .modified = file.lastModified(),
                               .path = file.filePath()});
        }
    }
    std::ranges::sort(backups, [](const Backup& a, const Backup& b) {
        return std::tie(a.day, a.modified) > std::tie(b.day, b.modified);
    });
    std::vector<KeyLock> locks;
    for (const Backup& backup : backups) {
        const std::optional<KeyLock> lock = backupLock(backup.path);
        if (lock && std::ranges::find(locks, lock->keyId(), &KeyLock::keyId) == locks.end()) {
            locks.push_back(*lock);
        }
    }
    return locks;
}

BackupInfo inspectBackup(const QString& filePath, const std::optional<EncryptionKey>& key)
{
    if (!QFileInfo(filePath).isFile()) {
        throw BackupError(BackupError::Reason::NotABackup, "No such file");
    }
    try {
        const int newest = Migrator::loadFromDirectory().back().version;
        if (lockOf(filePath)) {
            // SQLite cannot read it inside the backup: from a copy, encrypted as well.
            const QTemporaryDir dir;
            const QString copy = dir.filePath(QStringLiteral("backup.sqlite"));
            const std::optional<EncryptionKey> copyKey = extract(filePath, copy, key);
            SQLite::Database db = openFile(copy, SQLite::OPEN_READONLY, copyKey);
            return check(db, newest, true);
        }
        SQLite::Database db(filePath.toStdString(), SQLite::OPEN_READONLY);
        return check(db, newest, false);
    } catch (const SQLite::Exception& e) { // cannot even be opened
        throw BackupError(BackupError::Reason::NotABackup, e.what());
    }
}

void restoreBackup(Database& db, const QString& backupFile, const QString& imagesDir,
                   const QString& workDir, const std::optional<EncryptionKey>& key)
{
    if (!QFileInfo(backupFile).isFile()) {
        throw BackupError(BackupError::Reason::NotABackup, "No such file");
    }
    // The backup itself is never changed: the work is done on a copy, removed in any case.
    removeInterruptedRestore(workDir);
    try {
        restoreThrough(db, backupFile, imagesDir, restoreFile(workDir), key);
    } catch (...) {
        removeInterruptedRestore(workDir);
        throw;
    }
    removeInterruptedRestore(workDir);
}

void removeInterruptedRestore(const QString& workDir)
{
    const QString work = restoreFile(workDir);
    QFile::remove(work);
    QFile::remove(work + QStringLiteral("-journal"));
}

PlainBackups plainBackups(Database& db, const QString& folder)
{
    PlainBackups backups;
    SQLite::Statement known(db.connection(), "SELECT 1 FROM patient WHERE id = ?");
    for (const QFileInfo& file : QDir(folder).entryInfoList(
             {QStringLiteral("*.notamed"), QStringLiteral("*.notamed.old")}, QDir::Files)) {
        const QString path = file.filePath();
        if (file.size() == 0 || isEncryptedFile(path)) {
            continue; // encrypted, or not a database
        }
        try {
            SQLite::Database backup(path.toStdString(), SQLite::OPEN_READONLY);
            if (!isNotaMedBackup(backup)) {
                continue;
            }
            bool patients = false;
            bool own = false;
            if (backup.tableExists("patient")) {
                SQLite::Statement ids(backup, "SELECT id FROM patient");
                while (!own && ids.executeStep()) {
                    patients = true;
                    known.bind(1, ids.getColumn(0).getString());
                    own = known.executeStep();
                    known.reset();
                }
            }
            (own || !patients ? backups.own : backups.foreign) << path;
        } catch (const SQLite::Exception&) {
            backups.own << path; // damaged: said when it cannot be encrypted
        }
    }
    return backups;
}

void encryptBackup(const QString& filePath, const Encryption& encryption)
{
    const QString old = QStringLiteral(".old");
    if (filePath.endsWith(old) && !QFile::exists(filePath)) {
        return; // gone when the backup it was set aside for was encrypted
    }
    if (lockOf(filePath)) {
        return;
    }
    const QString part = filePath + QStringLiteral(".part");
    QFile::remove(part);
    try {
        const QTemporaryDir staging;
        const QString copy = staging.filePath(QStringLiteral("backup.sqlite"));
        encryptPlain(filePath, copy, encryption.key);
        writeEncrypted(part, encryption.lock, copy);
        replaceWith(part, filePath);
    } catch (const BackupError&) {
        QFile::remove(part);
        throw;
    } catch (const std::exception& e) {
        QFile::remove(part);
        throw BackupError(BackupError::Reason::CannotWrite, e.what());
    }
    // The readable one, set aside meanwhile: another program (an antivirus) may still hold it.
    for (int tries = 0; QFile::exists(filePath + old); ++tries) {
        if (tries == 5) {
            throw BackupError(BackupError::Reason::CannotWrite, "A readable copy is left");
        }
        QThread::msleep(200);
        QFile::remove(filePath + old);
    }
}

} // namespace notamed::data

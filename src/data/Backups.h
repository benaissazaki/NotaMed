#pragma once

#include "data/DataError.h"
#include "data/Encryption.h"

#include <QDate>
#include <QDateTime>
#include <QString>
#include <QStringList>

#include <optional>
#include <vector>

namespace notamed::data {

class Database;

// A backup is one file: a copy of the database made while it is in use, with the user's
// images (the logo) stored inside it, and a `backup_info` table that marks it as NotaMed's
// and says when it was made. It holds everything, so it can be copied anywhere.
//
// The backup of an encrypted database is encrypted with the same key: a file of NotaMed's own,
// with the locked key, then that copy. So the password or the recovery code is enough to read it
// on another computer. Nothing is ever written in clear where it goes.

class BackupError : public DataError
{
public:
    enum class Reason
    {
        CannotWrite,
        NotABackup,
        Damaged,
        TooNew, // made by a newer version of the application
        Locked, // encrypted, and the key given (if any) is not its own
    };

    BackupError(Reason reason, const std::string& message)
        : DataError(message)
        , m_reason(reason)
    {
    }

    [[nodiscard]] Reason reason() const { return m_reason; }

private:
    Reason m_reason;
};

// Writes a backup of `db`, with the images in `imagesDir`, to `filePath`, creating its
// folder if needed. The copy is checked before it replaces an earlier file of that name,
// which stays as it was on any failure. Throws BackupError.
void writeBackup(Database& db, const QString& imagesDir, const QString& filePath,
                 const QDateTime& now);

// --- Daily backups: one file a day in a folder, named "Sauvegarde 2026-12-11.notamed".

struct DailyBackup
{
    QDate day;
    QString path;
};

// Where the daily backup of `day` goes in `folder`.
[[nodiscard]] QString dailyBackupPath(const QString& folder, const QDate& day);

// Before today's backup `filePath` is replaced: when it holds more patients than `db` (that of
// another computer, on a USB stick chosen on a new one), renames it with its time,
// "Sauvegarde 2026-12-11 09-12.notamed", so that it is kept. One encrypted with another key is
// that of another computer: renamed with the start of its key's id, "Sauvegarde 2026-12-11
// 1a2b3c4d.notamed", one a day. Throws BackupError.
void keepFullerBackup(Database& db, const QString& filePath);

// The daily backups in `folder`, newest first. Files with any other name are left out.
[[nodiscard]] std::vector<DailyBackup> dailyBackups(const QString& folder);

// Which daily backups pruneBackups() keeps: the `daily` newest (at least the newest one,
// whatever the setting), and the newest of each month for `months` months.
struct Retention
{
    int daily = 30;
    int months = 12;
};

// Deletes the daily backups in `folder` that `retention` does not keep, counting months back
// from `today`; the same for those of each other computer (see keepFullerBackup). Also what an
// interrupted backup left (.part). Files with any other name are left alone.
void pruneBackups(const QString& folder, const QDate& today, const Retention& retention = {});

// What a backup holds, to show before restoring it.
struct BackupInfo
{
    QDateTime createdAt;
    int patients = 0;
    int consultations = 0;
};

// The lock of an encrypted backup, to get its key with the password or the recovery code; nothing
// when the file is anything else.
[[nodiscard]] std::optional<KeyLock> backupLock(const QString& filePath);

// The locks of the encrypted backups in `folders`, one for each key, from the latest backup made
// with it: that of the database is among them, when the database's own key file is lost.
[[nodiscard]] std::vector<KeyLock> backupLocks(const QStringList& folders);

// Reads the backup in `filePath` without changing it, with `key` if it is encrypted. Throws
// BackupError, for the same reasons restoreBackup() would refuse it: not a backup, damaged, made
// by a newer version, or locked.
[[nodiscard]] BackupInfo inspectBackup(const QString& filePath,
                                       const std::optional<EncryptionKey>& key = {});

// Replaces everything in `db` with the backup in `backupFile`, and puts its images that are
// missing back into `imagesDir`. The backup is checked, brought up to date (if an older
// version of the application made it) and cleaned in a working copy in `workDir`, then
// loaded in one step: on any failure, `db` stays as it was. Throws BackupError.
//
// `key` opens an encrypted backup; without one, the key of `db` is tried. `db` stays encrypted, or
// plain, as it was, whatever the backup is.
void restoreBackup(Database& db, const QString& backupFile, const QString& imagesDir,
                   const QString& workDir, const std::optional<EncryptionKey>& key = {});

// NotaMed backups that anyone can read.
struct PlainBackups
{
    QStringList own;     // of the data in the database
    QStringList foreign; // none of its patients is in the database: another computer's, say
};

// Those in `folder`, whatever their names, including what an interrupted or failed replacement
// left (.old).
[[nodiscard]] PlainBackups plainBackups(Database& db, const QString& folder);

// Removes from `workDir` what a restore left when the computer stopped half way.
void removeInterruptedRestore(const QString& workDir);

// Encrypts a backup made before encryption was turned on, in place. One already encrypted is left
// as it is. On any failure the backup stays as it was, or a readable copy of it stays beside the
// encrypted one. Throws BackupError.
void encryptBackup(const QString& filePath, const Encryption& encryption);

} // namespace notamed::data

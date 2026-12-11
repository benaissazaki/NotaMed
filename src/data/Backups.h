#pragma once

#include "data/DataError.h"

#include <QDateTime>
#include <QString>

namespace cabinet::data {

class Database;

// A backup is one file: a copy of the database made while it is in use, with the user's
// images (the logo) stored inside it, and a `backup_info` table that marks it as Cabinet's
// and says when it was made. It holds everything, so it can be copied anywhere.

class BackupError : public DataError
{
public:
    enum class Reason
    {
        CannotWrite,
        NotABackup,
        Damaged,
        TooNew, // made by a newer version of the application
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

// What a backup holds, to show before restoring it.
struct BackupInfo
{
    QDateTime createdAt;
    int patients = 0;
    int consultations = 0;
};

// Reads the backup in `filePath` without changing it. Throws BackupError, for the same
// reasons restoreBackup() would refuse it: not a backup, damaged, or made by a newer
// version.
[[nodiscard]] BackupInfo inspectBackup(const QString& filePath);

// Replaces everything in `db` with the backup in `backupFile`, and puts its images that are
// missing back into `imagesDir`. The backup is checked, brought up to date (if an older
// version of the application made it) and cleaned in a working copy in `workDir`, then
// loaded in one step: on any failure, `db` stays as it was. Throws BackupError.
void restoreBackup(Database& db, const QString& backupFile, const QString& imagesDir,
                   const QString& workDir);

} // namespace cabinet::data

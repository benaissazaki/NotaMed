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
    using DataError::DataError;
};

// Writes a backup of `db`, with the images in `imagesDir`, to `filePath`, creating its
// folder if needed. The copy is checked before it replaces an earlier file of that name,
// which stays as it was on any failure. Throws BackupError.
void writeBackup(Database& db, const QString& imagesDir, const QString& filePath,
                 const QDateTime& now);

} // namespace cabinet::data

#pragma once

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QString>

namespace notamed::app {

// Where to write a PDF preview named `fileName`: a folder in the temporary directory that
// only the user can read, since previews hold personal and medical details. Empty when the
// folder cannot be prepared.
[[nodiscard]] inline QString previewPath(const QString& fileName)
{
    const QString folder =
        QDir(QStandardPaths::writableLocation(QStandardPaths::TempLocation))
            .filePath(QCoreApplication::applicationName() + QStringLiteral("-preview"));
    if (!QDir().mkpath(folder) ||
        !QFile::setPermissions(folder, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner)) {
        return {};
    }
    return QDir(folder).filePath(fileName);
}

} // namespace notamed::app

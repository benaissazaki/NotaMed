#include "data/FileStore.h"

#include "data/DataError.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QUuid>

#include <utility>

namespace cabinet::data {

FileStore::FileStore(QString directory, QStringList acceptedSuffixes, qint64 maxSize)
    : m_directory(std::move(directory))
    , m_acceptedSuffixes(std::move(acceptedSuffixes))
    , m_maxSize(maxSize)
{
}

QString FileStore::defaultDataDirectory()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
}

QString FileStore::add(const QString& sourcePath) const
{
    using Reason = FileStoreError::Reason;
    const QFileInfo source(sourcePath);
    if (!source.isFile() || !source.isReadable()) {
        throw FileStoreError(Reason::Unreadable, "Cannot read " + sourcePath.toStdString());
    }
    const QString suffix = source.suffix().toLower();
    if (!m_acceptedSuffixes.contains(suffix)) {
        throw FileStoreError(Reason::UnsupportedType,
                             "Unsupported file type: " + suffix.toStdString());
    }
    if (source.size() > m_maxSize) {
        throw FileStoreError(Reason::TooLarge, "File too large: " + sourcePath.toStdString());
    }

    QDir dir(m_directory);
    if (!dir.exists()) {
        if (!QDir().mkpath(m_directory)) {
            throw FileStoreError(Reason::CannotWrite, "Cannot create " + m_directory.toStdString());
        }
        QFile::setPermissions(m_directory, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    }
    const QString name = QUuid::createUuidV7().toString(QUuid::WithoutBraces) + u'.' + suffix;
    const QString target = dir.filePath(name);
    if (!QFile::copy(sourcePath, target)) {
        throw FileStoreError(Reason::CannotWrite,
                             "Cannot copy the file to " + target.toStdString());
    }
    QFile::setPermissions(target, QFile::ReadOwner | QFile::WriteOwner);
    return name;
}

QString FileStore::pathOf(const QString& fileName) const
{
    return QDir(m_directory).filePath(fileName);
}

void FileStore::remove(const QString& fileName) const
{
    // Only plain names this store gave out: never a path that leaves the folder.
    if (fileName.isEmpty() || fileName.contains(u'/') || fileName.contains(u'\\') ||
        fileName.startsWith(u'.')) {
        return;
    }
    QFile::remove(pathOf(fileName));
}

} // namespace cabinet::data

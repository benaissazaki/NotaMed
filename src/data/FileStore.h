#pragma once

#include <QString>
#include <QStringList>
#include <QtTypes>

namespace notamed::data {

// Copies of the user's files (attachments, images…), kept in a folder of their own next
// to the database so they survive the original being moved or deleted. Each copy gets a
// new unique name, which the database records with what it belongs to.
//
//     const FileStore attachments(dataDir + "/attachments", {"pdf", "png", "jpg"}, 25 << 20);
class FileStore
{
public:
    // `directory` is created when the first file is added, readable by the user only.
    // `acceptedSuffixes` are lowercase.
    FileStore(QString directory, QStringList acceptedSuffixes, qint64 maxSize);

    // The folder for the application's data (next to the database).
    [[nodiscard]] static QString defaultDataDirectory();

    [[nodiscard]] QString directory() const { return m_directory; }
    [[nodiscard]] QStringList acceptedSuffixes() const { return m_acceptedSuffixes; }
    [[nodiscard]] qint64 maxSize() const { return m_maxSize; }

    // Copies a file into the store and returns the copy's name. Throws FileStoreError.
    [[nodiscard]] QString add(const QString& sourcePath) const;

    // Full path of a stored copy.
    [[nodiscard]] QString pathOf(const QString& fileName) const;

    // Deletes a stored copy; does nothing for an empty or unknown name.
    void remove(const QString& fileName) const;

private:
    QString m_directory;
    QStringList m_acceptedSuffixes;
    qint64 m_maxSize = 0;
};

} // namespace notamed::data

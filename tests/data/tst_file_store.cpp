#include "data/DataError.h"
#include "data/FileStore.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using notamed::data::FileStore;
using notamed::data::FileStoreError;

class TestFileStore : public QObject
{
    Q_OBJECT

private:
    static QString writeFile(const QString& path, const QByteArray& content = "content")
    {
        QFile file(path);
        if (file.open(QIODevice::WriteOnly)) {
            file.write(content);
        }
        return path;
    }

private slots:
    void storesPrivateCopies()
    {
        QTemporaryDir temp;
        const QString source = writeFile(temp.filePath(QStringLiteral("Scan Facture.PDF")));
        const FileStore store(temp.filePath(QStringLiteral("files")), {QStringLiteral("pdf")},
                              1024);
        const QString name = store.add(source);
        QVERIFY(name.endsWith(QStringLiteral(".pdf")));
        QVERIFY(QFile::exists(store.pathOf(name)));
        QVERIFY(QFile::exists(source)); // copied, not moved
#ifndef Q_OS_WIN
        // (On Windows, the user's data folder is already private.)
        QVERIFY(QFile(store.directory()).permissions().testFlag(QFile::ExeOwner));
        QVERIFY(!QFile(store.directory()).permissions().testFlag(QFile::ReadOther));
#endif
        QVERIFY(store.add(source) != name);

        store.remove(name);
        QVERIFY(!QFile::exists(store.pathOf(name)));
        store.remove(QStringLiteral("../Scan Facture.PDF")); // never outside the folder
        QVERIFY(QFile::exists(source));
    }

    void refusesUnsuitableFiles()
    {
        QTemporaryDir temp;
        const FileStore store(temp.filePath(QStringLiteral("files")), {QStringLiteral("png")}, 16);
        const auto reasonOf = [&](const QString& path) {
            try {
                (void)store.add(path);
            } catch (const FileStoreError& e) {
                return e.reason();
            }
            return FileStoreError::Reason::CannotWrite;
        };
        QCOMPARE(reasonOf(temp.filePath(QStringLiteral("missing.png"))),
                 FileStoreError::Reason::Unreadable);
        QCOMPARE(reasonOf(writeFile(temp.filePath(QStringLiteral("notes.txt")))),
                 FileStoreError::Reason::UnsupportedType);
        QCOMPARE(reasonOf(writeFile(temp.filePath(QStringLiteral("big.png")), QByteArray(17, 'x'))),
                 FileStoreError::Reason::TooLarge);
        QVERIFY(!QDir(store.directory()).exists());
    }
};

QTEST_GUILESS_MAIN(TestFileStore)
#include "tst_file_store.moc"

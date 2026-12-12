#include "data/Database.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using notamed::data::Database;

class TestDatabase : public QObject
{
    Q_OBJECT

private slots:
    void opensInMemoryWithForeignKeys()
    {
        Database db(Database::inMemory());
        QCOMPARE(db.connection().execAndGet("PRAGMA foreign_keys").getInt(), 1);
    }

    void createsFileInWalMode()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("test.sqlite"));

        Database db(path);
        QVERIFY(QFile::exists(path));
        QCOMPARE(db.connection().execAndGet("PRAGMA journal_mode").getString(), "wal");
    }

    void enforcesForeignKeys()
    {
        Database db(Database::inMemory());
        auto& c = db.connection();
        c.exec("CREATE TABLE parent (id TEXT PRIMARY KEY);"
               "CREATE TABLE child (parent_id TEXT NOT NULL REFERENCES parent(id))");
        QVERIFY_THROWS_EXCEPTION(SQLite::Exception, c.exec("INSERT INTO child VALUES ('missing')"));
    }

    void backsUpToFile()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString backupPath = dir.filePath(QStringLiteral("backup.sqlite"));

        {
            Database db(dir.filePath(QStringLiteral("main.sqlite")));
            db.connection().exec("CREATE TABLE t (v TEXT); INSERT INTO t VALUES ('hello')");
            db.backupTo(backupPath);
        }

        Database restored(backupPath);
        QCOMPARE(restored.connection().execAndGet("SELECT v FROM t").getString(), "hello");
    }
};

QTEST_GUILESS_MAIN(TestDatabase)
#include "tst_database.moc"

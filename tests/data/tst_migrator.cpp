#include "data/Database.h"
#include "data/Migrator.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using cabinet::data::Database;
using cabinet::data::Migration;
using cabinet::data::MigrationError;
using cabinet::data::Migrator;

namespace {

Migration migration(int version, const char* sql)
{
    return {.version = version,
            .name = QStringLiteral("%1_test.sql").arg(version, 4, 10, QLatin1Char('0')),
            .sql = sql};
}

void writeFile(const QString& path, const QByteArray& content)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

} // namespace

class TestMigrator : public QObject
{
    Q_OBJECT

private slots:
    void appliesMigrationsInOrder()
    {
        Database db(Database::inMemory());
        Migrator migrator(db.connection());

        // Deliberately out of order: the migrator sorts by version.
        const int applied = migrator.migrate({
            migration(2, "ALTER TABLE a ADD COLUMN y TEXT"),
            migration(1, "CREATE TABLE a (x TEXT)"),
        });

        QCOMPARE(applied, 2);
        QCOMPARE(migrator.currentVersion(), 2);
        db.connection().exec("INSERT INTO a (x, y) VALUES ('1', '2')");
    }

    void rerunIsNoop()
    {
        Database db(Database::inMemory());
        Migrator migrator(db.connection());
        const std::vector migrations{migration(1, "CREATE TABLE a (x TEXT)")};

        QCOMPARE(migrator.migrate(migrations), 1);
        QCOMPARE(migrator.migrate(migrations), 0);
        QCOMPARE(migrator.currentVersion(), 1);
    }

    void appliesOnlyPendingMigrations()
    {
        Database db(Database::inMemory());
        Migrator migrator(db.connection());

        QCOMPARE(migrator.migrate({migration(1, "CREATE TABLE a (x TEXT)")}), 1);
        QCOMPARE(migrator.migrate({migration(1, "CREATE TABLE a (x TEXT)"),
                                   migration(2, "CREATE TABLE b (x TEXT)")}),
                 1);
        QCOMPARE(migrator.currentVersion(), 2);
    }

    void failedMigrationRollsBack()
    {
        Database db(Database::inMemory());
        Migrator migrator(db.connection());

        QVERIFY_THROWS_EXCEPTION(
            MigrationError,
            migrator.migrate({
                migration(1, "CREATE TABLE a (x TEXT)"),
                migration(2, "CREATE TABLE b (x TEXT); INSERT INTO missing VALUES (1)"),
            }));

        QCOMPARE(migrator.currentVersion(), 1);
        QVERIFY(db.connection().tableExists("a"));
        QVERIFY(!db.connection().tableExists("b"));
    }

    void refusesNewerSchema()
    {
        Database db(Database::inMemory());
        db.connection().exec("PRAGMA user_version = 3");
        Migrator migrator(db.connection());

        QVERIFY_THROWS_EXCEPTION(cabinet::data::DatabaseTooNewError,
                                 migrator.migrate({migration(1, "CREATE TABLE a (x TEXT)")}));
        QVERIFY(!db.connection().tableExists("a"));
        QCOMPARE(migrator.currentVersion(), 3);
    }

    void rejectsDuplicateVersions()
    {
        Database db(Database::inMemory());
        Migrator migrator(db.connection());

        QVERIFY_THROWS_EXCEPTION(MigrationError,
                                 migrator.migrate({migration(1, "CREATE TABLE a (x TEXT)"),
                                                   migration(1, "CREATE TABLE b (x TEXT)")}));
        QCOMPARE(migrator.currentVersion(), 0);
    }

    void supportsTriggersAndSemicolonsInStrings()
    {
        Database db(Database::inMemory());
        Migrator migrator(db.connection());

        migrator.migrate({migration(1, R"sql(
            CREATE TABLE note (body TEXT, updated_at TEXT);
            CREATE TRIGGER note_touch AFTER UPDATE OF body ON note
            BEGIN
                UPDATE note SET updated_at = 'touched; yes' WHERE rowid = NEW.rowid;
            END;
            INSERT INTO note (body) VALUES ('a;b');
        )sql")});

        auto& c = db.connection();
        c.exec("UPDATE note SET body = 'c'");
        QCOMPARE(c.execAndGet("SELECT updated_at FROM note").getString(), "touched; yes");
    }

    void loadsFromDirectorySorted()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeFile(dir.filePath(QStringLiteral("0002_second.sql")), "CREATE TABLE b (x TEXT);");
        writeFile(dir.filePath(QStringLiteral("0001_first.sql")), "CREATE TABLE a (x TEXT);");

        const auto migrations = Migrator::loadFromDirectory(dir.path());
        QCOMPARE(migrations.size(), 2U);
        QCOMPARE(migrations[0].version, 1);
        QCOMPARE(migrations[0].name, QStringLiteral("0001_first.sql"));
        QCOMPARE(migrations[1].version, 2);
    }

    void rejectsInvalidFileName()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeFile(dir.filePath(QStringLiteral("initial.sql")), "SELECT 1;");

        QVERIFY_THROWS_EXCEPTION(MigrationError, (void)Migrator::loadFromDirectory(dir.path()));
    }

    void rejectsMissingDirectory()
    {
        QVERIFY_THROWS_EXCEPTION(MigrationError,
                                 (void)Migrator::loadFromDirectory(QStringLiteral("/nonexistent")));
    }

    void embeddedMigrationsApply()
    {
        const auto migrations = Migrator::loadFromDirectory();
        QVERIFY(!migrations.empty());

        Database db(Database::inMemory());
        Migrator migrator(db.connection());
        QCOMPARE(migrator.migrate(migrations), static_cast<int>(migrations.size()));
        QCOMPARE(migrator.currentVersion(), migrations.back().version);
        QVERIFY(db.connection().tableExists("meta"));
    }
};

QTEST_GUILESS_MAIN(TestMigrator)
#include "tst_migrator.moc"

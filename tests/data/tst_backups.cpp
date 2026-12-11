#include "data/Backups.h"
#include "data/Database.h"
#include "data/Migrator.h"
#include "data/repositories/PatientRepository.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <SQLiteCpp/Database.h>
#include <memory>

using namespace cabinet;

namespace {

const QDateTime kNow(QDate(2026, 12, 11), QTime(18, 40));

void touch(const QString& path, const QByteArray& content)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}

// What a backup file holds, read with plain SQLite.
struct Contents
{
    std::string application;
    std::string createdAt;
    int patients = 0;
    QByteArray logo;
    std::string journalMode;
};

Contents read(const QString& path)
{
    SQLite::Database db(path.toStdString(), SQLite::OPEN_READONLY);
    Contents c;
    c.application =
        db.execAndGet("SELECT value FROM backup_info WHERE key = 'application'").getString();
    c.createdAt =
        db.execAndGet("SELECT value FROM backup_info WHERE key = 'created_at'").getString();
    c.patients = db.execAndGet("SELECT count(*) FROM patient").getInt();
    SQLite::Statement logo(db, "SELECT data FROM backup_image WHERE name = 'logo.png'");
    if (logo.executeStep()) {
        const SQLite::Column data = logo.getColumn(0);
        c.logo = QByteArray(static_cast<const char*>(data.getBlob()), data.getBytes());
    }
    c.journalMode = db.execAndGet("PRAGMA journal_mode").getString();
    return c;
}

} // namespace

class TestBackups : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    QString m_imagesDir;
    std::unique_ptr<data::Database> m_db;

    void addPatient(const QString& lastName)
    {
        core::Patient p;
        p.lastName = lastName;
        p.firstName = QStringLiteral("Fatima");
        p.insertionDate = kNow.date();
        data::PatientRepository(m_db->connection()).create(p, kNow.date());
    }

    [[nodiscard]] QString path(const char* name) const { return m_dir.filePath(name); }

private slots:
    void init()
    {
        QVERIFY(m_dir.isValid());
        m_imagesDir = m_dir.filePath(QStringLiteral("images-%1").arg(QTest::currentTestFunction()));
        QVERIFY(QDir().mkpath(m_imagesDir));
        // A real file, in WAL mode like the application's.
        m_db = std::make_unique<data::Database>(
            m_dir.filePath(QStringLiteral("%1.sqlite").arg(QTest::currentTestFunction())));
        data::Migrator(m_db->connection()).migrate(data::Migrator::loadFromDirectory());
    }

    void cleanup() { m_db.reset(); }

    void holdsTheDataAndTheImages()
    {
        addPatient(QStringLiteral("Benali"));
        touch(QDir(m_imagesDir).filePath(QStringLiteral("logo.png")), "PNG data");

        const QString backup = path("folder/holds.cabinet"); // its folder is created
        data::writeBackup(*m_db, m_imagesDir, backup, kNow);

        const Contents c = read(backup);
        QCOMPARE(c.application, std::string("cabinet"));
        QCOMPARE(c.createdAt, std::string("2026-12-11T18:40:00"));
        QCOMPARE(c.patients, 1);
        QCOMPARE(c.logo, QByteArray("PNG data"));
        QCOMPARE(c.journalMode, std::string("delete")); // one file, nothing beside it
        QVERIFY(!QFile::exists(backup + QStringLiteral(".part")));
        QVERIFY(!QFile::exists(backup + QStringLiteral(".old")));
    }

    void replacesAnEarlierBackup()
    {
        const QString backup = path("replaces.cabinet");
        data::writeBackup(*m_db, m_imagesDir, backup, kNow);
        addPatient(QStringLiteral("Benali"));
        data::writeBackup(*m_db, m_imagesDir, backup, kNow.addSecs(60));

        QCOMPARE(read(backup).patients, 1);
        QCOMPARE(read(backup).createdAt, std::string("2026-12-11T18:41:00"));
        QVERIFY(!QFile::exists(backup + QStringLiteral(".old")));
    }

    void keepsTheEarlierBackupWhenItCannotBeReplaced()
    {
        const QString backup = path("kept.cabinet");
        data::writeBackup(*m_db, m_imagesDir, backup, kNow);
        addPatient(QStringLiteral("Benali"));
        // The earlier backup cannot be set aside (a folder is in the way).
        QVERIFY(QDir().mkpath(backup + QStringLiteral(".old/locked")));

        QVERIFY_THROWS_EXCEPTION(data::BackupError,
                                 data::writeBackup(*m_db, m_imagesDir, backup, kNow));
        QCOMPARE(read(backup).patients, 0); // as it was
        QVERIFY(!QFile::exists(backup + QStringLiteral(".part")));
    }

    void bringsBackTheOnlyCopyOfAnEarlierBackup()
    {
        const QString backup = path("only.cabinet");
        data::writeBackup(*m_db, m_imagesDir, backup, kNow);
        // An earlier write stopped once the backup was set aside: that is the only copy.
        QVERIFY(QFile::rename(backup, backup + QStringLiteral(".old")));
        addPatient(QStringLiteral("Benali"));

        data::writeBackup(*m_db, m_imagesDir, backup, kNow);
        QCOMPARE(read(backup).patients, 1);
        QVERIFY(!QFile::exists(backup + QStringLiteral(".old")));
    }

    void failsWhenTheFolderCannotBeCreated()
    {
        touch(path("blocker"), "a file, where the folder would go");
        QVERIFY_THROWS_EXCEPTION(
            data::BackupError,
            data::writeBackup(*m_db, m_imagesDir, path("blocker/Cabinet/x.cabinet"), kNow));
    }

    void failsWhenAnImageCannotBeRead()
    {
        const QString logo = QDir(m_imagesDir).filePath(QStringLiteral("logo.png"));
        touch(logo, "PNG data");
        QVERIFY(QFile::setPermissions(logo, QFileDevice::Permissions()));
        if (QFile(logo).open(QIODevice::ReadOnly)) {
            QSKIP("Files stay readable here (running as root?)");
        }
        const QString backup = path("unreadable.cabinet");
        QVERIFY_THROWS_EXCEPTION(data::BackupError,
                                 data::writeBackup(*m_db, m_imagesDir, backup, kNow));
        QVERIFY(!QFile::exists(backup));
        QVERIFY(!QFile::exists(backup + QStringLiteral(".part")));
    }
};

QTEST_GUILESS_MAIN(TestBackups)
#include "tst_backups.moc"

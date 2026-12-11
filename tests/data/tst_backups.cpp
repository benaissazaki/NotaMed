#include "data/Backups.h"
#include "data/Database.h"
#include "data/Migrator.h"
#include "data/repositories/ConsultationRepository.h"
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

    core::Patient addPatient(const QString& lastName)
    {
        core::Patient p;
        p.lastName = lastName;
        p.firstName = QStringLiteral("Fatima");
        p.insertionDate = kNow.date();
        return data::PatientRepository(m_db->connection()).create(p, kNow.date());
    }

    [[nodiscard]] QString path(const char* name) const { return m_dir.filePath(name); }

    [[nodiscard]] QStringList patientNames() const
    {
        QStringList names;
        for (const auto& p : data::PatientRepository(m_db->connection()).list()) {
            names << p.lastName;
        }
        return names;
    }

    [[nodiscard]] QString workDir() const
    {
        return m_dir.filePath(QStringLiteral("work-%1").arg(QTest::currentTestFunction()));
    }

    // Reading and restoring `backup` both fail for `reason`, and change nothing.
    void refused(const QString& backup, data::BackupError::Reason reason)
    {
        try {
            (void)data::inspectBackup(backup);
            QFAIL("read");
        } catch (const data::BackupError& e) {
            QCOMPARE(e.reason(), reason);
        }
        const QStringList before = patientNames();
        try {
            data::restoreBackup(*m_db, backup, m_imagesDir, workDir());
            QFAIL("restored");
        } catch (const data::BackupError& e) {
            QCOMPARE(e.reason(), reason);
        }
        QCOMPARE(patientNames(), before);
        QVERIFY(QDir(workDir()).isEmpty());
    }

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

    // --- Reading, then restoring

    void readsWhatABackupHolds()
    {
        const core::Patient benali = addPatient(QStringLiteral("Benali"));
        addPatient(QStringLiteral("Zerrouki"));
        core::Consultation c;
        c.patientId = benali.id;
        c.date = kNow.date();
        data::ConsultationRepository(m_db->connection()).create(c, kNow.date());
        const QString backup = path("reads.cabinet");
        data::writeBackup(*m_db, m_imagesDir, backup, kNow);
        const QByteArray bytes = [&] {
            QFile f(backup);
            return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
        }();

        const data::BackupInfo info = data::inspectBackup(backup);
        QCOMPARE(info.createdAt, kNow);
        QCOMPARE(info.patients, 2);
        QCOMPARE(info.consultations, 1);
        // Read only: the file is as it was, with nothing beside it.
        QFile after(backup);
        QVERIFY(after.open(QIODevice::ReadOnly));
        QCOMPARE(after.readAll(), bytes);
        QCOMPARE(QDir(m_dir.path()).entryList({QStringLiteral("reads.cabinet*")}).size(), 1);
    }

    void readsAnOlderBackup()
    {
        // Made by a version without consultations: none are counted.
        data::Database old(m_dir.filePath(QStringLiteral("older.sqlite")));
        auto migrations = data::Migrator::loadFromDirectory();
        migrations.resize(2);
        data::Migrator(old.connection()).migrate(migrations);
        const QString backup = path("older.cabinet");
        data::writeBackup(old, m_imagesDir, backup, kNow);

        const data::BackupInfo info = data::inspectBackup(backup);
        QCOMPARE(info.patients, 0);
        QCOMPARE(info.consultations, 0);
    }

    void refusesABackupWithoutADate()
    {
        const QString backup = path("nodate.cabinet");
        data::writeBackup(*m_db, m_imagesDir, backup, kNow);
        SQLite::Database(backup.toStdString(), SQLite::OPEN_READWRITE)
            .exec("UPDATE backup_info SET value = 'yesterday' WHERE key = 'created_at'");
        refused(backup, data::BackupError::Reason::Damaged);
    }

    void restoresTheDataAndTheImages()
    {
        addPatient(QStringLiteral("Benali"));
        const QString logo = QDir(m_imagesDir).filePath(QStringLiteral("logo.png"));
        touch(logo, "PNG data");
        const QString backup = path("restores.cabinet");
        data::writeBackup(*m_db, m_imagesDir, backup, kNow);
        const QByteArray backupBytes = [&] {
            QFile f(backup);
            return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
        }();
        // Later: another patient, and the logo is lost.
        addPatient(QStringLiteral("Zerrouki"));
        QVERIFY(QFile::remove(logo));

        data::restoreBackup(*m_db, backup, m_imagesDir, workDir());
        QCOMPARE(patientNames(), QStringList{QStringLiteral("Benali")});
        QFile restored(logo);
        QVERIFY(restored.open(QIODevice::ReadOnly));
        QCOMPARE(restored.readAll(), QByteArray("PNG data"));
        // A plain database again, still in WAL mode, still usable.
        QVERIFY(!m_db->connection().tableExists("backup_info"));
        QVERIFY(!m_db->connection().tableExists("backup_image"));
        QCOMPARE(m_db->connection().execAndGet("PRAGMA journal_mode").getString(),
                 std::string("wal"));
        addPatient(QStringLiteral("Haddad"));
        QCOMPARE(patientNames().size(), 2);
        // The backup itself is untouched, and nothing is left behind.
        QFile after(backup);
        QVERIFY(after.open(QIODevice::ReadOnly));
        QCOMPARE(after.readAll(), backupBytes);
        QVERIFY(QDir(workDir()).isEmpty());
    }

    void bringsAnOlderBackupUpToDate()
    {
        // A backup made by a version that only had patients.
        data::Database old(m_dir.filePath(QStringLiteral("old.sqlite")));
        auto migrations = data::Migrator::loadFromDirectory();
        const int newest = migrations.back().version;
        migrations.resize(2);
        data::Migrator(old.connection()).migrate(migrations);
        core::Patient p;
        p.lastName = QStringLiteral("Benali");
        p.firstName = QStringLiteral("Fatima");
        p.insertionDate = kNow.date();
        data::PatientRepository(old.connection()).create(p, kNow.date());
        const QString backup = path("old.cabinet");
        data::writeBackup(old, m_imagesDir, backup, kNow);

        data::restoreBackup(*m_db, backup, m_imagesDir, workDir());
        QCOMPARE(patientNames(), QStringList{QStringLiteral("Benali")});
        QCOMPARE(data::Migrator(m_db->connection()).currentVersion(), newest);
        QVERIFY(m_db->connection().tableExists("consultation"));
    }

    void refusesWhatIsNotABackup()
    {
        addPatient(QStringLiteral("Benali"));
        touch(path("notes.cabinet"), "Some notes, not a database");
        refused(path("notes.cabinet"), data::BackupError::Reason::NotABackup);
        refused(path("missing.cabinet"), data::BackupError::Reason::NotABackup);
        // A database, but not a backup: the application's own, say.
        refused(m_dir.filePath(QStringLiteral("refusesWhatIsNotABackup.sqlite")),
                data::BackupError::Reason::NotABackup);
    }

    void refusesADamagedBackup()
    {
        for (int i = 0; i < 200; ++i) { // a few pages of patients
            addPatient(QStringLiteral("Patient%1").arg(i));
        }
        const QString backup = path("damaged.cabinet");
        data::writeBackup(*m_db, m_imagesDir, backup, kNow);
        // A worn USB stick: the end of the file is garbage.
        QFile file(backup);
        QVERIFY(file.open(QIODevice::ReadWrite));
        QVERIFY(file.seek(file.size() - 8192));
        file.write(QByteArray(4096, '\xff'));
        file.close();
        refused(backup, data::BackupError::Reason::Damaged);
    }

    void refusesABackupFromANewerVersion()
    {
        const QString backup = path("newer.cabinet");
        data::writeBackup(*m_db, m_imagesDir, backup, kNow);
        SQLite::Database(backup.toStdString(), SQLite::OPEN_READWRITE)
            .exec("PRAGMA user_version = 9999");
        addPatient(QStringLiteral("Benali"));
        refused(backup, data::BackupError::Reason::TooNew);
    }

    void changesNothingWhenTheLoadFails()
    {
        const QString backup = path("pages.cabinet");
        data::writeBackup(*m_db, m_imagesDir, backup, kNow);
        // A backup with other page sizes cannot be loaded into a WAL database.
        {
            SQLite::Database other(backup.toStdString(), SQLite::OPEN_READWRITE);
            other.exec("PRAGMA page_size = 8192");
            other.exec("VACUUM");
        }
        addPatient(QStringLiteral("Benali"));
        QCOMPARE(data::inspectBackup(backup).patients, 0); // a sound backup to read

        try {
            data::restoreBackup(*m_db, backup, m_imagesDir, workDir());
            QFAIL("restored");
        } catch (const data::BackupError& e) {
            QCOMPARE(e.reason(), data::BackupError::Reason::CannotWrite);
        }
        QCOMPARE(patientNames(), QStringList{QStringLiteral("Benali")});
        QVERIFY(QDir(workDir()).isEmpty());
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

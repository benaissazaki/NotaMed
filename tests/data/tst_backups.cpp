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

using namespace notamed;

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

        const QString backup = path("folder/holds.notamed"); // its folder is created
        data::writeBackup(*m_db, m_imagesDir, backup, kNow);

        const Contents c = read(backup);
        QCOMPARE(c.application, std::string("notamed"));
        QCOMPARE(c.createdAt, std::string("2026-12-11T18:40:00"));
        QCOMPARE(c.patients, 1);
        QCOMPARE(c.logo, QByteArray("PNG data"));
        QCOMPARE(c.journalMode, std::string("delete")); // one file, nothing beside it
        QVERIFY(!QFile::exists(backup + QStringLiteral(".part")));
        QVERIFY(!QFile::exists(backup + QStringLiteral(".old")));
    }

    void replacesAnEarlierBackup()
    {
        const QString backup = path("replaces.notamed");
        data::writeBackup(*m_db, m_imagesDir, backup, kNow);
        addPatient(QStringLiteral("Benali"));
        data::writeBackup(*m_db, m_imagesDir, backup, kNow.addSecs(60));

        QCOMPARE(read(backup).patients, 1);
        QCOMPARE(read(backup).createdAt, std::string("2026-12-11T18:41:00"));
        QVERIFY(!QFile::exists(backup + QStringLiteral(".old")));
    }

    void keepsTheEarlierBackupWhenItCannotBeReplaced()
    {
        const QString backup = path("kept.notamed");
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
        const QString backup = path("only.notamed");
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
            data::writeBackup(*m_db, m_imagesDir, path("blocker/NotaMed/x.notamed"), kNow));
    }

    // --- Daily backups

    void namesBackupsByDay()
    {
        QCOMPARE(data::dailyBackupPath(QStringLiteral("/backups"), QDate(2026, 12, 11)),
                 QStringLiteral("/backups/Sauvegarde 2026-12-11.notamed"));
    }

    void listsTheDailyBackupsNewestFirst()
    {
        const QString folder = path("list");
        QVERIFY(QDir().mkpath(folder));
        for (const QDate day : {QDate(2026, 12, 9), QDate(2026, 12, 11), QDate(2026, 11, 30)}) {
            touch(data::dailyBackupPath(folder, day), "x");
        }
        // Not daily backups: left out.
        for (const char* name :
             {"Sauvegarde 2026-12-10.notamed.old", "Sauvegarde 2026-13-01.notamed",
              "Sauvegarde 2026-12-10 avant restauration.notamed", "notes.txt"}) {
            touch(QDir(folder).filePath(name), "x");
        }

        const auto backups = data::dailyBackups(folder);
        QCOMPARE(backups.size(), std::size_t(3));
        QCOMPARE(backups.at(0).day, QDate(2026, 12, 11));
        QCOMPARE(backups.at(0).path, data::dailyBackupPath(folder, QDate(2026, 12, 11)));
        QCOMPARE(backups.at(1).day, QDate(2026, 12, 9));
        QCOMPARE(backups.at(2).day, QDate(2026, 11, 30));
    }

    void keeps30DaysAndOnePerMonthForAYear()
    {
        const QString folder = path("prune");
        QVERIFY(QDir().mkpath(folder));
        const QDate today(2026, 12, 11);
        for (QDate day = today.addDays(-500); day <= today; day = day.addDays(1)) {
            touch(data::dailyBackupPath(folder, day), "x");
        }
        touch(QDir(folder).filePath(
                  QStringLiteral("Sauvegarde 2025-01-02 avant restauration.notamed")),
              "x");

        data::pruneBackups(folder, today);
        const auto kept = data::dailyBackups(folder);
        // The 30 newest: 12 November to 11 December.
        QCOMPARE(kept.at(0).day, today);
        QCOMPARE(kept.at(29).day, QDate(2026, 11, 12));
        // Then the last day of each earlier month, back to December 2025 (a year).
        QCOMPARE(kept.at(30).day, QDate(2026, 10, 31));
        QCOMPARE(kept.at(31).day, QDate(2026, 9, 30));
        QCOMPARE(kept.back().day, QDate(2025, 12, 31));
        QCOMPARE(kept.size(), std::size_t(30 + 11));
        // Other files are left alone.
        QVERIFY(QFile::exists(QDir(folder).filePath(
            QStringLiteral("Sauvegarde 2025-01-02 avant restauration.notamed"))));
    }

    void keepsWhatTheRetentionSays()
    {
        const QString folder = path("retention");
        QVERIFY(QDir().mkpath(folder));
        const QDate today(2026, 12, 11);
        for (QDate day = today.addDays(-200); day <= today; day = day.addDays(1)) {
            touch(data::dailyBackupPath(folder, day), "x");
        }

        data::pruneBackups(folder, today, {.daily = 7, .months = 3});
        const auto kept = data::dailyBackups(folder);
        // 5 to 11 December, then the end of November, October and September.
        QCOMPARE(kept.size(), std::size_t(7 + 3));
        QCOMPARE(kept.at(6).day, QDate(2026, 12, 5));
        QCOMPARE(kept.at(7).day, QDate(2026, 11, 30));
        QCOMPARE(kept.back().day, QDate(2026, 9, 30));
    }

    void alwaysKeepsTheNewestBackup()
    {
        const QString folder = path("newest");
        QVERIFY(QDir().mkpath(folder));
        const QDate today(2026, 12, 11);
        touch(data::dailyBackupPath(folder, today), "x");
        touch(data::dailyBackupPath(folder, today.addDays(-1)), "x");

        data::pruneBackups(folder, today, {.daily = 0, .months = -5});
        const auto kept = data::dailyBackups(folder);
        QCOMPARE(kept.size(), std::size_t(1));
        QCOMPARE(kept.front().day, today);
    }

    void keepsEverythingWhileThereAreFewBackups()
    {
        const QString folder = path("few");
        QVERIFY(QDir().mkpath(folder));
        for (int i = 0; i < 10; ++i) {
            touch(data::dailyBackupPath(folder, QDate(2026, 12, 11).addDays(-i * 3)), "x");
        }
        data::pruneBackups(folder, QDate(2026, 12, 11));
        QCOMPARE(data::dailyBackups(folder).size(), std::size_t(10));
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
        const QString backup = path("reads.notamed");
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
        QCOMPARE(QDir(m_dir.path()).entryList({QStringLiteral("reads.notamed*")}).size(), 1);
    }

    void readsAnOlderBackup()
    {
        // Made by a version without consultations: none are counted.
        data::Database old(m_dir.filePath(QStringLiteral("older.sqlite")));
        auto migrations = data::Migrator::loadFromDirectory();
        migrations.resize(2);
        data::Migrator(old.connection()).migrate(migrations);
        const QString backup = path("older.notamed");
        data::writeBackup(old, m_imagesDir, backup, kNow);

        const data::BackupInfo info = data::inspectBackup(backup);
        QCOMPARE(info.patients, 0);
        QCOMPARE(info.consultations, 0);
    }

    void refusesABackupWithoutADate()
    {
        const QString backup = path("nodate.notamed");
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
        const QString backup = path("restores.notamed");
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
        const QString backup = path("old.notamed");
        data::writeBackup(old, m_imagesDir, backup, kNow);

        data::restoreBackup(*m_db, backup, m_imagesDir, workDir());
        QCOMPARE(patientNames(), QStringList{QStringLiteral("Benali")});
        QCOMPARE(data::Migrator(m_db->connection()).currentVersion(), newest);
        QVERIFY(m_db->connection().tableExists("consultation"));
    }

    void refusesWhatIsNotABackup()
    {
        addPatient(QStringLiteral("Benali"));
        touch(path("notes.notamed"), "Some notes, not a database");
        refused(path("notes.notamed"), data::BackupError::Reason::NotABackup);
        refused(path("missing.notamed"), data::BackupError::Reason::NotABackup);
        // A database, but not a backup: the application's own, say.
        refused(m_dir.filePath(QStringLiteral("refusesWhatIsNotABackup.sqlite")),
                data::BackupError::Reason::NotABackup);
    }

    void refusesADamagedBackup()
    {
        for (int i = 0; i < 200; ++i) { // a few pages of patients
            addPatient(QStringLiteral("Patient%1").arg(i));
        }
        const QString backup = path("damaged.notamed");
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
        const QString backup = path("newer.notamed");
        data::writeBackup(*m_db, m_imagesDir, backup, kNow);
        SQLite::Database(backup.toStdString(), SQLite::OPEN_READWRITE)
            .exec("PRAGMA user_version = 9999");
        addPatient(QStringLiteral("Benali"));
        refused(backup, data::BackupError::Reason::TooNew);
    }

    void changesNothingWhenTheLoadFails()
    {
        const QString backup = path("pages.notamed");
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
        QFile::setPermissions(logo, QFileDevice::Permissions());
        if (QFile(logo).open(QIODevice::ReadOnly)) {
            QSKIP("Files stay readable here (Windows, or running as root)");
        }
        const QString backup = path("unreadable.notamed");
        QVERIFY_THROWS_EXCEPTION(data::BackupError,
                                 data::writeBackup(*m_db, m_imagesDir, backup, kNow));
        QVERIFY(!QFile::exists(backup));
        QVERIFY(!QFile::exists(backup + QStringLiteral(".part")));
    }
};

QTEST_GUILESS_MAIN(TestBackups)
#include "tst_backups.moc"

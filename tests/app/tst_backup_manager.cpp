#include "AppServices.h"
#include "TestEnvironment.h"
#include "controllers/BackupManager.h"
#include "controllers/BackupSettings.h"
#include "core/licensing/License.h"
#include "data/Backups.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTest>

#include <memory>

using notamed::app::BackupManager;
using notamed::app::BackupSettings;
namespace data = notamed::data;

class TestBackupManager : public QObject
{
    Q_OBJECT

    std::unique_ptr<TestEnvironment> m_env;
    QDateTime m_now;

    void start(const QByteArray& licenseKey = {})
    {
        m_env.reset(); // its destructor unregisters the services: before the new ones
        m_env = std::make_unique<TestEnvironment>(licenseKey);
        backups().setClock([this] { return m_now; });
    }

    BackupManager& backups() { return *m_env->services->backups(); }
    [[nodiscard]] QString folder() const { return m_env->backupDir.path(); }
    [[nodiscard]] QString today(const QString& in) const
    {
        return data::dailyBackupPath(in, m_now.date());
    }
    [[nodiscard]] static int patientsIn(const QString& backup)
    {
        return data::inspectBackup(backup).patients;
    }

    [[nodiscard]] int patients() const
    {
        return m_env->db->connection().execAndGet("SELECT COUNT(*) FROM patient").getInt();
    }

    [[nodiscard]] static QUrl url(const QString& path) { return QUrl::fromLocalFile(path); }

    void addPatient()
    {
        notamed::core::Patient p;
        p.lastName = QStringLiteral("Benali");
        p.firstName = QStringLiteral("Fatima");
        p.insertionDate = m_now.date();
        m_env->services->patients().create(p, m_now.date());
    }

    // A folder that cannot be created: a file is where it would go.
    [[nodiscard]] QString unreachable(const char* name) const
    {
        const QString blocker = m_env->filesDir.filePath(QString::fromLatin1(name));
        QFile file(blocker);
        if (file.open(QIODevice::WriteOnly)) {
            file.write("x");
        }
        return blocker + QStringLiteral("/NotaMed");
    }

private slots:
    void init()
    {
        m_now = QDateTime(QDate(2026, 12, 11), QTime(9, 12));
        start();
    }

    void cleanup() { m_env.reset(); }

    void backsUpOncePerDay()
    {
        QVERIFY(!backups().lastBackup().isValid());
        QSignalSpy changed(&backups(), &BackupManager::statusChanged);

        backups().backUpIfDue();
        QVERIFY(QFile::exists(today(folder())));
        QCOMPARE(backups().lastBackup(), m_now);
        QVERIFY(backups().error().isEmpty());
        QCOMPARE(changed.count(), 1);

        // Started again later the same day: today's backup is there already.
        addPatient();
        m_now = m_now.addSecs(3600);
        backups().backUpIfDue();
        QCOMPARE(patientsIn(today(folder())), 0);
        QCOMPARE(changed.count(), 1);

        m_now = m_now.addDays(1);
        backups().backUpIfDue();
        QCOMPARE(patientsIn(today(folder())), 1);
        QCOMPARE(data::dailyBackups(folder()).size(), std::size_t(2));
    }

    void makesTodaysBackupAgainIfItWasDeleted()
    {
        backups().backUpIfDue();
        QVERIFY(QFile::remove(today(folder())));
        backups().backUpIfDue();
        QVERIFY(QFile::exists(today(folder())));
    }

    void quittingReplacesTodaysBackup()
    {
        backups().backUpIfDue(); // at startup
        addPatient();
        QVERIFY(backups().backUpNow()); // on quitting
        QCOMPARE(patientsIn(today(folder())), 1);
        QCOMPARE(data::dailyBackups(folder()).size(), std::size_t(1));
    }

    // A new computer is given the USB stick that holds today's backup of the old one.
    void keepsTheBackupOfAnotherComputer()
    {
        addPatient();
        addPatient();
        QVERIFY(backups().backUpNow());
        const QTemporaryDir stick;
        QVERIFY(QFile::copy(today(folder()), today(stick.path())));

        start(); // the new computer, with one patient added to try it
        addPatient();
        m_now = m_now.addSecs(3600);
        BackupSettings().chooseFolder(url(stick.path()));
        QVERIFY(backups().backUpNow());
        QVERIFY(backups().backUpNow()); // on quitting

        const QString old = stick.filePath(QStringLiteral("Sauvegarde 2026-12-11 09-12.notamed"));
        QCOMPARE(patientsIn(old), 2);
        QCOMPARE(patientsIn(today(stick.path())), 1);

        // It can be restored, and the next backup holds it all.
        QVERIFY(backups().restore(url(old)).value(QStringLiteral("ok")).toBool());
        QCOMPARE(patients(), 2);
        QVERIFY(backups().backUpNow());
        QCOMPARE(patientsIn(today(stick.path())), 2);
        QCOMPARE(patientsIn(old), 2);
    }

    void keepsBackupsHereWhenTheFolderIsMissing()
    {
        QVERIFY(backups().backUpNow());
        const QDateTime reached = m_now;

        // The USB stick is unplugged.
        BackupSettings().chooseFolder(QUrl::fromLocalFile(unreachable("stick")));
        m_now = m_now.addDays(1);
        QVERIFY(!backups().backUpNow());
        QVERIFY(QFile::exists(today(backups().fallbackFolder())));
        QCOMPARE(backups().error(),
                 QStringLiteral("The folder %1 cannot be reached: today's backup was kept on this "
                                "computer, in %2.")
                     .arg(BackupSettings().folder(), backups().fallbackFolder()));
        QCOMPARE(backups().lastBackup(), reached);

        // Plugged back in, the next day: the chosen folder again.
        QVERIFY(QFile::remove(m_env->filesDir.filePath(QStringLiteral("stick"))));
        m_now = m_now.addDays(1);
        backups().backUpIfDue();
        QVERIFY(QFile::exists(today(BackupSettings().folder())));
        QVERIFY(backups().error().isEmpty());
        QCOMPARE(backups().lastBackup(), m_now);
    }

    void saysWhenNoBackupCouldBeWritten()
    {
        BackupSettings().chooseFolder(QUrl::fromLocalFile(unreachable("stick")));
        QFile fallback(backups().fallbackFolder()); // a file where the fallback goes
        QVERIFY(fallback.open(QIODevice::WriteOnly));
        fallback.close();

        QVERIFY(!backups().backUpNow());
        QCOMPARE(backups().error(), QStringLiteral("The backup could not be written."));
        QVERIFY(!backups().lastBackup().isValid());
    }

    void prunesAsTheSettingsSay()
    {
        BackupSettings settings;
        settings.setDaily(7);
        settings.setMonths(0);
        for (int day = 0; day < 10; ++day) {
            backups().backUpIfDue();
            m_now = m_now.addDays(1);
        }
        const auto kept = data::dailyBackups(folder());
        QCOMPARE(kept.size(), std::size_t(7));
        QCOMPARE(kept.front().day, QDate(2026, 12, 20));
    }

    void saysWhenTheLastBackupWasMade()
    {
        QCOMPARE(backups().lastBackupText(), QStringLiteral("No backup yet."));
        QVERIFY(backups().backUpNow());
        QCOMPARE(backups().lastBackupText(), QStringLiteral("Last backup: today at 09:12."));
        m_now = m_now.addDays(1);
        QCOMPARE(backups().lastBackupText(), QStringLiteral("Last backup: 11/12/2026 at 09:12."));
    }

    void warnsAfterAWeekWithoutBackup()
    {
        QVERIFY(backups().backUpNow());
        BackupSettings().chooseFolder(QUrl::fromLocalFile(unreachable("stick")));
        for (int day = 1; day < BackupManager::kOverdueDays; ++day) {
            m_now = m_now.addDays(1);
            backups().backUpIfDue();
            QVERIFY(!backups().overdue());
        }
        m_now = m_now.addDays(1);
        backups().backUpIfDue();
        QVERIFY(backups().overdue());
        QCOMPARE(backups().overdueText(),
                 QStringLiteral("No backup in the folder %1 since 11/12/2026.")
                     .arg(BackupSettings().folder()));

        // The stick is back: the warning goes.
        QVERIFY(QFile::remove(m_env->filesDir.filePath(QStringLiteral("stick"))));
        QVERIFY(backups().backUpNow());
        QVERIFY(!backups().overdue());
    }

    void waitsAWeekBeforeWarningANewInstall()
    {
        BackupSettings().chooseFolder(QUrl::fromLocalFile(unreachable("stick")));
        QVERIFY(!backups().overdue()); // not started yet
        backups().backUpIfDue();       // the first start
        m_now = m_now.addDays(BackupManager::kOverdueDays - 1);
        backups().backUpIfDue();
        QVERIFY(!backups().overdue());
        m_now = m_now.addDays(1);
        QVERIFY(backups().overdue());
        QCOMPARE(backups().overdueText(),
                 QStringLiteral("No backup in the folder %1 since 11/12/2026.")
                     .arg(BackupSettings().folder()));
    }

    void previewsABackup()
    {
        addPatient();
        QVERIFY(backups().backUpNow());
        const QVariantMap preview = backups().preview(url(today(folder())));
        QVERIFY(preview.value("ok").toBool());
        QCOMPARE(preview.value("text").toString(),
                 QStringLiteral("Backup of 11/12/2026 at 09:12: 1 patient(s), 0 consultation(s)."
                                "\n\nThe current data will be replaced. A copy of it is kept "
                                "first, in the backup folder."));
    }

    void restoresAfterCopyingTheCurrentData()
    {
        addPatient();
        QVERIFY(backups().backUpNow());
        const QString backup = today(folder());
        m_now = m_now.addSecs(3600);
        addPatient();
        QSignalSpy listsReload(m_env->services.get(), &notamed::app::AppServices::patientsChanged);

        const QVariantMap result = backups().restore(url(backup));
        QVERIFY(result.value("ok").toBool());
        QCOMPARE(
            result.value("text").toString(),
            QStringLiteral("The backup of 11/12/2026 at 09:12 was restored. The data from "
                           "before is in « Sauvegarde avant restauration 2026-12-11 10-12 »."));
        QCOMPARE(patients(), 1);
        QCOMPARE(listsReload.count(), 1);

        // The copy holds the data from before: restoring it undoes the restore.
        const QString copy = QDir(folder()).filePath(
            QStringLiteral("Sauvegarde avant restauration 2026-12-11 10-12.notamed"));
        QCOMPARE(patientsIn(copy), 2);
        // In the same minute: that copy stays, the new one is named apart.
        QCOMPARE(backups().restore(url(copy)).value("text").toString(),
                 QStringLiteral("The backup of 11/12/2026 at 10:12 was restored. The data from "
                                "before is in « Sauvegarde avant restauration 2026-12-11 10-12 "
                                "(2) »."));
        QCOMPARE(patients(), 2);
        QCOMPARE(patientsIn(copy), 2);
    }

    void refusesAFileThatIsNotABackup()
    {
        addPatient();
        const QString notes = m_env->filesDir.filePath(QStringLiteral("notes.notamed"));
        QFile file(notes);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("Not a backup");
        file.close();

        const QString refused = QStringLiteral("This file is not a NotaMed backup.");
        QCOMPARE(backups().preview(url(notes)).value("text").toString(), refused);
        const QVariantMap result = backups().restore(url(notes));
        QVERIFY(!result.value("ok").toBool());
        QCOMPARE(result.value("text").toString(), refused);
        QCOMPARE(patients(), 1);
        QVERIFY(QDir(folder()).entryList(QDir::Files).isEmpty()); // no copy made for nothing
    }

    void restoresNothingWithoutACopyFirst()
    {
        QVERIFY(backups().backUpNow());
        const QString backup = m_env->filesDir.filePath(QStringLiteral("chosen.notamed"));
        QVERIFY(QFile::copy(today(folder()), backup));
        addPatient();
        // Neither the chosen folder nor the fallback can take the copy.
        BackupSettings().chooseFolder(url(unreachable("stick")));
        QFile fallback(backups().fallbackFolder());
        QVERIFY(fallback.open(QIODevice::WriteOnly));
        fallback.close();

        const QVariantMap result = backups().restore(url(backup));
        QVERIFY(!result.value("ok").toBool());
        QCOMPARE(result.value("text").toString(),
                 QStringLiteral("The current data could not be copied first, so nothing was "
                                "restored."));
        QCOMPARE(patients(), 1);
    }

    void pruningKeepsTheCopiesBeforeRestoring()
    {
        QVERIFY(backups().backUpNow());
        QVERIFY(backups().restore(url(today(folder()))).value("ok").toBool());
        BackupSettings settings;
        settings.setDaily(1);
        settings.setMonths(0);
        for (int day = 0; day < 3; ++day) {
            m_now = m_now.addDays(1);
            backups().backUpIfDue();
        }
        QCOMPARE(
            QDir(folder()).entryList({QStringLiteral("Sauvegarde avant*")}, QDir::Files).size(), 1);
    }

    void backsUpWithoutALicence()
    {
        start(notamed::core::licenseKeyPair(QByteArray(32, '\x03')).publicKey);
        QVERIFY(m_env->services->license()->readOnly());
        QVERIFY(backups().backUpNow());
        QVERIFY(QFile::exists(today(folder())));
    }
};

QTEST_GUILESS_MAIN(TestBackupManager)
#include "tst_backup_manager.moc"

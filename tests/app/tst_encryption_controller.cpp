#include "EncryptionController.h"
#include "TestEnvironment.h"
#include "Unlocker.h"
#include "data/Backups.h"

#include <QDir>
#include <QFile>
#include <QPdfDocument>
#include <QPrinter>
#include <QTest>

#include <memory>

using notamed::app::BackupManager;
using notamed::app::EncryptionController;
namespace data = notamed::data;

namespace {
const QString kPassword = QStringLiteral("secret01");
}

class TestEncryptionController : public QObject
{
    Q_OBJECT

    std::unique_ptr<TestEnvironment> m_env;
    QDateTime m_now;

    BackupManager& backups() { return *m_env->services->backups(); }
    [[nodiscard]] QString folder() const { return m_env->backupDir.path(); }
    [[nodiscard]] static QUrl url(const QString& path) { return QUrl::fromLocalFile(path); }

    void addPatient(const QString& lastName)
    {
        notamed::core::Patient p;
        p.lastName = lastName;
        p.firstName = QStringLiteral("Fatima");
        p.insertionDate = m_now.date();
        m_env->services->patients().create(p, m_now.date());
    }
    [[nodiscard]] qsizetype patients() const
    {
        return static_cast<qsizetype>(m_env->services->patients().list().size());
    }
    [[nodiscard]] QString databaseFile() const
    {
        return m_env->filesDir.filePath(QStringLiteral("notamed.sqlite"));
    }

private slots:
    void init()
    {
        m_env.reset();
        m_env = std::make_unique<TestEnvironment>(true);
        m_now = QDateTime(QDate(2026, 12, 26), QTime(9, 0));
        backups().setClock([this] { return m_now; });
        addPatient(QStringLiteral("Benali"));
    }

    void cleanup() { m_env.reset(); }

    void refusesAPasswordThatCannotBeUsed()
    {
        EncryptionController encryption;
        QVERIFY(!encryption.prepare(QStringLiteral("court"), QStringLiteral("court")));
        QVERIFY(!encryption.error().isEmpty());
        QVERIFY(!encryption.prepare(kPassword, QStringLiteral("secret02")));
        QVERIFY(!encryption.error().isEmpty());
        QVERIFY(encryption.recoveryCode().isEmpty());
        QVERIFY(!encryption.turnOn());
        QVERIFY(!encryption.enabled());
    }

    void changesNothingUntilTheCodeIsKept()
    {
        EncryptionController encryption;
        QVERIFY(encryption.prepare(kPassword, kPassword));
        QVERIFY(!encryption.recoveryCode().isEmpty());
        QVERIFY(!encryption.enabled());
        encryption.forget(); // cancelled
        QVERIFY(encryption.recoveryCode().isEmpty());
        QVERIFY(!encryption.turnOn());
        QVERIFY(!data::Database::isEncrypted(databaseFile()));
    }

    void printsTheCode()
    {
        EncryptionController encryption;
        QVERIFY(encryption.prepare(kPassword, kPassword));
        QPrinter pdf(QPrinter::HighResolution);
        pdf.setOutputFormat(QPrinter::PdfFormat);
        pdf.setPageSize(QPageSize(QPageSize::A5));
        pdf.setOutputFileName(m_env->filesDir.filePath(QStringLiteral("code.pdf")));
        QVERIFY(encryption.printCodeOn(pdf));

        QPdfDocument document;
        QCOMPARE(document.load(pdf.outputFileName()), QPdfDocument::Error::None);
        QCOMPARE(document.pageCount(), 1);
        const QString text = document.getAllText(0).text();
        for (const QString& group : encryption.recoveryCode().split(u'-')) {
            QVERIFY2(text.contains(group), qPrintable(text));
        }
        const QString shots = qEnvironmentVariable("NOTAMED_SCREENSHOT_DIR");
        if (!shots.isEmpty()) {
            document.render(0, QSize(630, 893)).save(shots + QStringLiteral("/recovery.png"));
        }
        // Without a code there is nothing to print.
        encryption.forget();
        QVERIFY(!encryption.printCodeOn(pdf));
    }

    void protectsTheDataAndTheBackups()
    {
        m_now = m_now.addDays(-1);
        QVERIFY(backups().backUpNow());
        const QString yesterday = data::dailyBackupPath(folder(), m_now.date());
        m_now = m_now.addDays(1);
        QVERIFY(backups().backUpNow());
        const QString today = data::dailyBackupPath(folder(), m_now.date());
        // Kept under other names, or on this computer: found as well.
        const QString before = QDir(folder()).filePath(QStringLiteral("avant.notamed"));
        QVERIFY(QFile::copy(yesterday, before));
        QVERIFY(QDir().mkpath(backups().fallbackFolder()));
        QVERIFY(QFile::copy(
            yesterday, QDir(backups().fallbackFolder()).filePath(QStringLiteral("ici.notamed"))));
        QFile notes(QDir(folder()).filePath(QStringLiteral("notes.notamed")));
        QVERIFY(notes.open(QIODevice::WriteOnly));
        notes.write("Not a backup");
        notes.close();

        EncryptionController encryption;
        QCOMPARE(encryption.plainBackups(), 0); // not a concern while it is off
        QVERIFY(encryption.prepare(kPassword, kPassword));
        const QString code = encryption.recoveryCode();
        QVERIFY(encryption.turnOn());
        QVERIFY(encryption.enabled());
        QVERIFY(encryption.recoveryCode().isEmpty());
        QVERIFY(data::Database::isEncrypted(databaseFile()));
        QCOMPARE(patients(), 1);
        QVERIFY(data::backupLock(today)); // made again
        QVERIFY(data::backupLock(today)->unlockWithCode(code));

        QCOMPARE(encryption.plainBackups(), 3);
        encryption.encryptBackups();
        QVERIFY(encryption.encryptingBackups());
        QTRY_VERIFY(!encryption.encryptingBackups());
        QCOMPARE(encryption.plainBackups(), 0);
        QCOMPARE(encryption.failedBackups(), 0);
        QVERIFY(data::backupLock(yesterday));
        QVERIFY(data::backupLock(before));

        // The backups made here need no password here.
        addPatient(QStringLiteral("Zerrouki"));
        QVERIFY(backups().preview(url(before)).value(QStringLiteral("ok")).toBool());
        m_now = m_now.addSecs(60);
        QVERIFY(backups().restore(url(before)).value(QStringLiteral("ok")).toBool());
        QCOMPARE(patients(), 1);
        QVERIFY(encryption.enabled());
    }

    // What notamed_import kept of the database before encryption was turned on.
    void protectsTheCopyMadeBeforeAnImport()
    {
        const QString copy = databaseFile() + QStringLiteral(".before-import");
        m_env->db->backupTo(copy);
        EncryptionController encryption;
        QVERIFY(encryption.prepare(kPassword, kPassword));
        QVERIFY(encryption.turnOn());
        QCOMPARE(encryption.plainBackups(), 1);
        encryption.encryptBackups();
        QTRY_VERIFY(!encryption.encryptingBackups());
        QCOMPARE(encryption.failedBackups(), 0);
        QCOMPARE(encryption.plainBackups(), 0);
        QVERIFY(data::Database::isEncrypted(copy));
        const auto lock = data::KeyLock::load(data::Database::keyFilePath(copy));
        QVERIFY(lock && lock->unlock(kPassword));
    }

    void remembersWhetherItIsOn()
    {
        QVERIFY(!EncryptionController::knownToBeOff()); // never open here
        EncryptionController::remember(false);
        QVERIFY(EncryptionController::knownToBeOff());
        EncryptionController encryption;
        QVERIFY(encryption.prepare(kPassword, kPassword));
        QVERIFY(encryption.turnOn());
        QVERIFY(!EncryptionController::knownToBeOff());
        QVERIFY(encryption.turnOff(kPassword));
        QVERIFY(EncryptionController::knownToBeOff());
    }

    // The key file is lost, and the backups have the locks of two computers: only the one that
    // opens the data counts.
    void unlocksWithTheRightLockOnly()
    {
        const QString otherPassword = QStringLiteral("secret02");
        const QString changed = QStringLiteral("nouveau1");
        const data::EncryptionKey own = data::EncryptionKey::generate();
        const data::EncryptionKey other = data::EncryptionKey::generate();
        const auto ownLock = data::KeyLock::create(own, kPassword);
        const auto otherLock = data::KeyLock::create(other, otherPassword);
        const QString keyFile = m_env->filesDir.filePath(QStringLiteral("lost.key"));
        notamed::app::Unlocker unlocker(
            {otherLock.lock, ownLock.lock},
            [&own](const data::EncryptionKey& key) { return key == own; }, keyFile);
        QVERIFY(!unlocker.unlock(otherPassword));
        QVERIFY(!unlocker.checkCode(otherLock.recoveryCode));
        QVERIFY(!unlocker.choosePassword(changed, changed));
        QVERIFY(!QFile::exists(keyFile));
        QVERIFY(!unlocker.encryption());

        QVERIFY(unlocker.unlock(kPassword));
        QVERIFY(unlocker.encryption()->key == own);
        QVERIFY(unlocker.checkCode(ownLock.recoveryCode));
        QVERIFY(unlocker.choosePassword(changed, changed));
        QVERIFY(data::KeyLock::load(keyFile)->unlock(changed) == own);
    }

    void saysHowManyBackupsItCouldNotProtect()
    {
        m_now = m_now.addDays(-1);
        QVERIFY(backups().backUpNow());
        const QString yesterday = data::dailyBackupPath(folder(), m_now.date());
        m_now = m_now.addDays(1);
        EncryptionController encryption;
        QVERIFY(encryption.prepare(kPassword, kPassword));
        QVERIFY(encryption.turnOn());
        QCOMPARE(encryption.plainBackups(), 1);
        // It cannot be replaced: a folder is in the way.
        QVERIFY(QDir().mkpath(yesterday + QStringLiteral(".old/locked")));
        encryption.encryptBackups();
        QTRY_VERIFY(!encryption.encryptingBackups());
        QCOMPARE(encryption.failedBackups(), 1);
        QCOMPARE(encryption.plainBackups(), 1);
        QCOMPARE(data::inspectBackup(yesterday).patients, 1); // as it was
    }

    void changesThePasswordAndTurnsOff()
    {
        EncryptionController encryption;
        QVERIFY(encryption.prepare(kPassword, kPassword));
        QVERIFY(encryption.turnOn());
        const QString changed = QStringLiteral("secret02");

        QVERIFY(!encryption.changePassword(changed, changed, changed));
        QVERIFY(!encryption.error().isEmpty());
        QVERIFY(!encryption.changePassword(kPassword, QStringLiteral("court"),
                                           QStringLiteral("court")));
        QVERIFY(encryption.changePassword(kPassword, changed, changed));
        QVERIFY(encryption.error().isEmpty());
        const QString today = data::dailyBackupPath(folder(), m_now.date());
        QVERIFY(data::backupLock(today)->unlock(changed)); // made again

        QVERIFY(!encryption.turnOff(kPassword));
        QVERIFY(encryption.enabled());
        QVERIFY(encryption.turnOff(changed));
        QVERIFY(!encryption.enabled());
        QVERIFY(!data::Database::isEncrypted(databaseFile()));
        QCOMPARE(patients(), 1);
        QCOMPARE(data::inspectBackup(today).patients, 1); // plain again
    }

    // A locked backup, on a computer without a password: its password is asked, and the computer
    // stays without one.
    void restoresALockedBackupIntoPlainData()
    {
        EncryptionController encryption;
        QVERIFY(encryption.prepare(kPassword, kPassword));
        const QString code = encryption.recoveryCode();
        QVERIFY(encryption.turnOn());
        const QString file = m_env->filesDir.filePath(QStringLiteral("locked.notamed"));
        QVERIFY(QFile::copy(data::dailyBackupPath(folder(), m_now.date()), file));
        QVERIFY(encryption.turnOff(kPassword));
        addPatient(QStringLiteral("Zerrouki"));

        for (const QString& secret : {kPassword, code.toLower()}) {
            const QVariantMap locked = backups().preview(url(file));
            QVERIFY(!locked.value(QStringLiteral("ok")).toBool());
            QVERIFY(locked.value(QStringLiteral("locked")).toBool());
            QVERIFY(!backups().restore(url(file)).value(QStringLiteral("ok")).toBool());
            QCOMPARE(patients(), 2);
            QVERIFY(!backups().unlock(url(file), QStringLiteral("secret02")));
            QVERIFY(backups().unlock(url(file), secret));
            QVERIFY(backups().preview(url(file)).value(QStringLiteral("ok")).toBool());
            m_now = m_now.addSecs(60);
            QVERIFY(backups().restore(url(file)).value(QStringLiteral("ok")).toBool());
            QCOMPARE(patients(), 1);
            QVERIFY(!encryption.enabled());
            QVERIFY(!data::Database::isEncrypted(databaseFile()));
            addPatient(QStringLiteral("Zerrouki"));
        }
    }
};

QTEST_MAIN(TestEncryptionController)
#include "tst_encryption_controller.moc"

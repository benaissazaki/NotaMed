#include "LicenseManager.h"
#include "TestEnvironment.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <SQLiteCpp/Exception.h>

using cabinet::app::LicenseManager;
using namespace cabinet::core;

class TestLicenseManager : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<TestEnvironment> m_env;
    QTemporaryDir m_files;
    const LicenseKeyPair m_keys = licenseKeyPair(QByteArray(32, '\x05'));
    const QByteArray m_machineId = "test-machine";

    std::unique_ptr<LicenseManager> manager(bool required = true)
    {
        auto m = std::make_unique<LicenseManager>(
            *m_env->db, m_files.path(), QStringLiteral("cabinet"),
            required ? m_keys.publicKey : QByteArray(), m_machineId);
        return m;
    }

    QString key(const QDate& expires = {}, const QString& machine = {},
                const QStringList& features = {QStringLiteral("agenda")})
    {
        License l;
        l.product = QStringLiteral("cabinet");
        l.licensee = QStringLiteral("Cabinet Dr Benali");
        l.edition = QStringLiteral("pro");
        l.features = features;
        l.expires = expires;
        l.machine = machine;
        return signLicense(licensePayload(l), m_keys.secretKey);
    }

    bool canWrite() const
    {
        try {
            m_env->db->connection().exec("INSERT INTO meta (key, value) VALUES ('probe', 'x') "
                                         "ON CONFLICT(key) DO UPDATE SET value = 'y'");
            return true;
        } catch (const SQLite::Exception&) {
            return false;
        }
    }

private slots:
    void init() { m_env = std::make_unique<TestEnvironment>(); }
    void cleanup() { m_env.reset(); }

    void isInertWhenNotRequired()
    {
        const auto m = manager(false);
        QVERIFY(!m->enabled());
        QCOMPARE(m->status(), QStringLiteral("notRequired"));
        QVERIFY(!m->readOnly());
        QVERIFY(m->hasFeature(QStringLiteral("anything")));
        QVERIFY(canWrite());
    }

    void isReadOnlyWithoutALicence()
    {
        const auto m = manager();
        QCOMPARE(m->status(), QStringLiteral("missing"));
        QVERIFY(m->readOnly());
        QVERIFY(!canWrite());
        // Reading still works.
        QCOMPARE(m_env->db->connection().execAndGet("SELECT count(*) FROM meta").getInt(), 1);
    }

    void activatesAndRemembersAValidKey()
    {
        auto m = manager();
        QSignalSpy changed(m.get(), &LicenseManager::changed);
        QVERIFY(m->activate(key()));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(m->status(), QStringLiteral("valid"));
        QVERIFY(!m->readOnly());
        QCOMPARE(m->licensee(), QStringLiteral("Cabinet Dr Benali"));
        QCOMPARE(m->edition(), QStringLiteral("pro"));
        QVERIFY(m->hasFeature(QStringLiteral("agenda")));
        QVERIFY(!m->hasFeature(QStringLiteral("billing")));
        QVERIFY(canWrite());
        QVERIFY(!QFile(m_files.filePath("license.key")).permissions().testFlag(QFile::ReadOther));

        // The next start finds it.
        m = manager();
        QCOMPARE(m->status(), QStringLiteral("valid"));

        m->remove();
        QCOMPARE(m->status(), QStringLiteral("missing"));
        QVERIFY(!canWrite());
    }

    void keepsTheCurrentLicenceWhenAKeyIsRefused()
    {
        const auto m = manager();
        QVERIFY(m->activate(key()));
        QVERIFY(!m->activate(QStringLiteral("not a key")));
        QCOMPARE(m->lastStatus(), QStringLiteral("malformed"));
        QCOMPARE(m->status(), QStringLiteral("valid"));

        const LicenseKeyPair other = licenseKeyPair(QByteArray(32, '\x06'));
        License l;
        l.product = QStringLiteral("cabinet");
        l.licensee = QStringLiteral("Forged");
        QVERIFY(!m->activate(signLicense(licensePayload(l), other.secretKey)));
        QCOMPARE(m->lastStatus(), QStringLiteral("badSignature"));
        QCOMPARE(m->licensee(), QStringLiteral("Cabinet Dr Benali"));
    }

    void bindsToAMachineAndExpires()
    {
        auto m = manager();
        QVERIFY(!m->activate(key({}, QStringLiteral("AAAA-BBBB-CCCC-DDDD"))));
        QCOMPARE(m->lastStatus(), QStringLiteral("wrongMachine"));
        QVERIFY(m->activate(key({}, m->machineCode())));

        QVERIFY(m->activate(key(QDate(2027, 1, 31))));
        m->setToday(QDate(2027, 1, 31));
        QVERIFY(!m->readOnly());
        m->setToday(QDate(2027, 2, 1));
        QCOMPARE(m->status(), QStringLiteral("expired"));
        QVERIFY(m->readOnly());
        QVERIFY(!canWrite());
    }

    void activatesFromAFile()
    {
        const auto m = manager();
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("cabinet.lic"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(key().toUtf8() + "\n");
        file.close();
        QVERIFY(m->activateFile(QUrl::fromLocalFile(path)));
        QCOMPARE(m->status(), QStringLiteral("valid"));
    }
};

QTEST_GUILESS_MAIN(TestLicenseManager)
#include "tst_license_manager.moc"

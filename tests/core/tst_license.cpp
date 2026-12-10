#include "core/licensing/License.h"

#include <QRegularExpression>
#include <QTest>

using namespace cabinet::core;

class TestLicense : public QObject
{
    Q_OBJECT

private:
    const LicenseKeyPair m_keys = licenseKeyPair(QByteArray(32, '\x07'));
    const QString m_machine = machineCode("machine-id-1", QStringLiteral("cabinet"));
    const QDate m_today{2026, 12, 10};

    License license() const
    {
        License l;
        l.product = QStringLiteral("cabinet");
        l.licensee = QStringLiteral("Cabinet Dr Benali");
        l.edition = QStringLiteral("pro");
        l.features = {QStringLiteral("agenda"), QStringLiteral("billing")};
        l.issued = QDate(2026, 12, 1);
        return l;
    }

    LicenseCheck check(const QString& key, const QString& machine = {}) const
    {
        return checkLicense(key, m_keys.publicKey, QStringLiteral("cabinet"),
                            machine.isEmpty() ? m_machine : machine, m_today);
    }

    QString issue(const License& l) const
    {
        return signLicense(licensePayload(l), m_keys.secretKey);
    }

private slots:
    void makesKeyPairs()
    {
        QCOMPARE(m_keys.secretKey.size(), 64);
        QCOMPARE(m_keys.publicKey.size(), 32);
        QCOMPARE(licenseKeyPair(QByteArray(32, '\x07')).publicKey, m_keys.publicKey);
        QVERIFY(licenseKeyPair(QByteArray(32, '\x08')).publicKey != m_keys.publicKey);
        QVERIFY(licenseKeyPair(QByteArray(31, '\x07')).publicKey.isEmpty());
    }

    void acceptsAValidKey()
    {
        const QString key = issue(license());
        QVERIFY(key.startsWith(QStringLiteral("LIC1.")));
        const LicenseCheck result = check(QStringLiteral("  ") + key + QStringLiteral("\n"));
        QCOMPARE(result.status, LicenseStatus::Valid);
        QCOMPARE(result.license, license());
    }

    void writesTheSamePayloadForTheSameLicense()
    {
        QCOMPARE(licensePayload(license()), licensePayload(license()));
        QVERIFY(!licensePayload(license()).contains("machine")); // empty fields left out
    }

    void refusesChangedKeys()
    {
        const QString key = issue(license());
        // Another payload under the same signature: the licensee changed.
        License forged = license();
        forged.edition = QStringLiteral("enterprise");
        const QString signature = key.section(u'.', 2);
        const QString payload = QString::fromLatin1(licensePayload(forged).toBase64(
            QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
        QCOMPARE(check(QStringLiteral("LIC1.") + payload + u'.' + signature).status,
                 LicenseStatus::BadSignature);

        // Signed with another vendor's key.
        const LicenseKeyPair other = licenseKeyPair(QByteArray(32, '\x09'));
        QCOMPARE(check(signLicense(licensePayload(license()), other.secretKey)).status,
                 LicenseStatus::BadSignature);
    }

    void checksProductExpiryAndMachine()
    {
        License l = license();
        l.product = QStringLiteral("other-app");
        QCOMPARE(check(issue(l)).status, LicenseStatus::WrongProduct);

        l = license();
        l.expires = QDate(2026, 12, 10);
        QCOMPARE(check(issue(l)).status, LicenseStatus::Valid); // last day still valid
        l.expires = QDate(2026, 12, 9);
        QCOMPARE(check(issue(l)).status, LicenseStatus::Expired);

        l = license();
        l.machine = m_machine;
        QCOMPARE(check(issue(l)).status, LicenseStatus::Valid);
        QCOMPARE(check(issue(l), machineCode("machine-id-2", QStringLiteral("cabinet"))).status,
                 LicenseStatus::WrongMachine);
    }

    void reportsMissingAndMalformedKeys()
    {
        QCOMPARE(check(QString()).status, LicenseStatus::Missing);
        QCOMPARE(check(QStringLiteral("   ")).status, LicenseStatus::Missing);
        QCOMPARE(check(QStringLiteral("hello")).status, LicenseStatus::Malformed);
        QCOMPARE(check(QStringLiteral("LIC1.abc")).status, LicenseStatus::Malformed);
        QCOMPARE(check(QStringLiteral("LIC1.@@@.###")).status, LicenseStatus::Malformed);
        const QString key = issue(license());
        QCOMPARE(check(key.left(key.size() - 4)).status, LicenseStatus::Malformed); // cut
    }

    void namesMachinesReadably()
    {
        static const QRegularExpression shape(
            QStringLiteral("^([0-9A-HJKMNP-TV-Z]{4}-){3}[0-9A-HJKMNP-TV-Z]{4}$"));
        QVERIFY2(shape.match(m_machine).hasMatch(), qPrintable(m_machine));
        QCOMPARE(machineCode("machine-id-1", QStringLiteral("cabinet")), m_machine);   // stable
        QVERIFY(machineCode("machine-id-1", QStringLiteral("notes")) != m_machine); // per app
        QVERIFY(machineCode("machine-id-2", QStringLiteral("cabinet")) != m_machine);
    }
};

QTEST_APPLESS_MAIN(TestLicense)
#include "tst_license.moc"

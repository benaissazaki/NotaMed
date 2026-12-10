#include "data/Database.h"
#include "data/Migrator.h"
#include "data/repositories/PatientRepository.h"

#include <QTest>

#include <memory>

using namespace cabinet;
using core::Patient;
using core::PatientProblem;

namespace {

const QDate kToday(2026, 12, 10);

Patient patient(const QString& lastName, const QString& firstName, const QDate& birthDate = {},
                const QString& phone = {})
{
    Patient p;
    p.lastName = lastName;
    p.firstName = firstName;
    p.birthDate = birthDate;
    p.phone = phone;
    p.insertionDate = kToday;
    return p;
}

QStringList names(const std::vector<Patient>& patients)
{
    QStringList list;
    for (const Patient& p : patients) {
        list << p.lastName + u' ' + p.firstName;
    }
    return list;
}

} // namespace

class TestPatientRepository : public QObject
{
    Q_OBJECT

    std::unique_ptr<data::Database> m_db;
    std::unique_ptr<data::PatientRepository> m_repo;

private slots:
    void init()
    {
        m_db = std::make_unique<data::Database>(data::Database::inMemory());
        data::Migrator(m_db->connection()).migrate(data::Migrator::loadFromDirectory());
        m_repo = std::make_unique<data::PatientRepository>(m_db->connection());
    }

    void cleanup()
    {
        m_repo.reset();
        m_db.reset();
    }

    void createsAndReadsBack()
    {
        Patient input = patient(QStringLiteral(" Benali "), QStringLiteral("Fatima"),
                                QDate(1950, 3, 12), QStringLiteral("0555 12 34 56"));
        input.address = QStringLiteral("12 rue Didouche\nAlger");
        const Patient stored = m_repo->create(input, kToday);

        QVERIFY(!stored.id.isNull());
        QCOMPARE(stored.lastName, QStringLiteral("Benali")); // normalized
        QCOMPARE(stored.birthDate, QDate(1950, 3, 12));
        QCOMPARE(stored.address, input.address);
        QCOMPARE(stored.insertionDate, kToday);
        QVERIFY(stored.createdAt.isValid());
        QCOMPARE(m_repo->findById(stored.id), std::optional(stored));
    }

    void storesUnknownBirthDate()
    {
        const Patient stored =
            m_repo->create(patient(QStringLiteral("B"), QStringLiteral("F")), kToday);
        QVERIFY(!stored.birthDate.isValid());
    }

    void rejectsInvalidPatient()
    {
        try {
            m_repo->create(patient({}, QStringLiteral("Fatima")), kToday);
            QFAIL("expected InvalidPatientError");
        } catch (const data::InvalidPatientError& e) {
            QCOMPARE(e.problems(), std::vector{PatientProblem::MissingLastName});
        }
        QVERIFY(m_repo->list().empty());
    }

    void updates()
    {
        Patient p =
            m_repo->create(patient(QStringLiteral("Benali"), QStringLiteral("Fatima")), kToday);
        p.phone = QStringLiteral("0555 00 00 00");
        const Patient updated = m_repo->update(p, kToday);
        QCOMPARE(updated.phone, p.phone);
        QCOMPARE(updated.createdAt, p.createdAt);
        QVERIFY(updated.updatedAt >= p.updatedAt);
        // The search follows the change.
        QCOMPARE(m_repo->list(QStringLiteral("0555 00")).size(), std::size_t(1));
    }

    void updateOrRemoveUnknownThrows()
    {
        Patient p = patient(QStringLiteral("B"), QStringLiteral("F"));
        p.id = QUuid::createUuidV7();
        QVERIFY_THROWS_EXCEPTION(data::NotFoundError, m_repo->update(p, kToday));
        QVERIFY_THROWS_EXCEPTION(data::NotFoundError, m_repo->remove(p.id));
    }

    void removes()
    {
        const Patient p = m_repo->create(patient(QStringLiteral("B"), QStringLiteral("F")), kToday);
        m_repo->remove(p.id);
        QCOMPARE(m_repo->findById(p.id), std::nullopt);
    }

    void listsSortedByName()
    {
        m_repo->create(patient(QStringLiteral("Zerrouki"), QStringLiteral("Amine")), kToday);
        m_repo->create(patient(QStringLiteral("Élias"), QStringLiteral("Karim")), kToday);
        m_repo->create(patient(QStringLiteral("Benali"), QStringLiteral("Yacine")), kToday);
        m_repo->create(patient(QStringLiteral("Benali"), QStringLiteral("Amel")), kToday);
        QCOMPARE(names(m_repo->list()),
                 (QStringList{"Benali Amel", "Benali Yacine", "Élias Karim", "Zerrouki Amine"}));
    }

    void searches()
    {
        m_repo->create(patient(QStringLiteral("Bénali"), QStringLiteral("Fatima"),
                               QDate(1950, 3, 12), QStringLiteral("0555 12 34 56")),
                       kToday);
        m_repo->create(
            patient(QStringLiteral("Zerrouki"), QStringLiteral("Amine"), QDate(1980, 1, 2)),
            kToday);

        const QString fatima = QStringLiteral("Bénali Fatima");
        QCOMPARE(names(m_repo->list(QStringLiteral("benali"))), QStringList{fatima});
        QCOMPARE(names(m_repo->list(QStringLiteral("FATIMA ben"))), QStringList{fatima});
        QCOMPARE(names(m_repo->list(QStringLiteral("12/03/1950"))), QStringList{fatima});
        QCOMPARE(names(m_repo->list(QStringLiteral("0555123456"))), QStringList{fatima});
        QCOMPARE(names(m_repo->list(QStringLiteral("05.55.12.34.56"))), QStringList{fatima});
        QCOMPARE(names(m_repo->list(QStringLiteral("1950"))), QStringList{fatima});
        QVERIFY(m_repo->list(QStringLiteral("benali amine")).empty());
        QVERIFY(m_repo->list(QStringLiteral("100%")).empty()); // no LIKE wildcards
        QCOMPARE(m_repo->list(QStringLiteral("  ")).size(), std::size_t(2));
    }
};

QTEST_GUILESS_MAIN(TestPatientRepository)
#include "tst_patient_repository.moc"

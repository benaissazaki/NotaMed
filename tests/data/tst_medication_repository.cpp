#include "data/Database.h"
#include "data/Migrator.h"
#include "data/repositories/MedicationRepository.h"

#include <QTest>

#include <functional>
#include <memory>

using namespace notamed;
using core::Medication;
using core::MedicationProblem;

namespace {

Medication medication(const QString& name)
{
    Medication m;
    m.name = name;
    return m;
}

QStringList names(const std::vector<Medication>& medications)
{
    QStringList list;
    for (const Medication& m : medications) {
        list << m.name;
    }
    return list;
}

} // namespace

class TestMedicationRepository : public QObject
{
    Q_OBJECT

    std::unique_ptr<data::Database> m_db;
    std::unique_ptr<data::MedicationRepository> m_repo;

    std::vector<MedicationProblem> problemsOf(const std::function<void()>& f)
    {
        try {
            f();
        } catch (const data::InvalidMedicationError& e) {
            return e.problems();
        }
        return {};
    }

private slots:
    void init()
    {
        m_db = std::make_unique<data::Database>(data::Database::inMemory());
        data::Migrator(m_db->connection()).migrate(data::Migrator::loadFromDirectory());
        m_repo = std::make_unique<data::MedicationRepository>(m_db->connection());
    }

    void cleanup()
    {
        m_repo.reset();
        m_db.reset();
    }

    void createsAndReadsBack()
    {
        const Medication stored =
            m_repo->create(medication(QStringLiteral(" Doliprane  1000 mg ")));
        QVERIFY(!stored.id.isNull());
        QCOMPARE(stored.name, QStringLiteral("Doliprane 1000 mg"));
        QVERIFY(stored.createdAt.isValid());
        QCOMPARE(m_repo->findById(stored.id), std::optional(stored));
    }

    void rejectsMissingName()
    {
        QCOMPARE(problemsOf([&] { m_repo->create(medication(QStringLiteral("  "))); }),
                 std::vector{MedicationProblem::MissingName});
    }

    void rejectsDuplicateIgnoringCaseAndAccents()
    {
        m_repo->create(medication(QStringLiteral("Efferalgan")));
        QCOMPARE(problemsOf([&] { m_repo->create(medication(QStringLiteral("éfferalgan "))); }),
                 std::vector{MedicationProblem::DuplicateName});
        QCOMPARE(m_repo->list().size(), std::size_t(1));
    }

    void updatesIncludingCaseOfItsOwnName()
    {
        Medication m = m_repo->create(medication(QStringLiteral("doliprane")));
        m.name = QStringLiteral("Doliprane"); // same medication: not a duplicate of itself
        const Medication updated = m_repo->update(m);
        QCOMPARE(updated.name, QStringLiteral("Doliprane"));
        QCOMPARE(updated.createdAt, m.createdAt);

        m_repo->create(medication(QStringLiteral("Spasfon")));
        m.name = QStringLiteral("SPASFON");
        QCOMPARE(problemsOf([&] { m_repo->update(m); }),
                 std::vector{MedicationProblem::DuplicateName});
    }

    void updateOrRemoveUnknownThrows()
    {
        Medication m = medication(QStringLiteral("Doliprane"));
        m.id = QUuid::createUuidV7();
        QVERIFY_THROWS_EXCEPTION(data::NotFoundError, m_repo->update(m));
        QVERIFY_THROWS_EXCEPTION(data::NotFoundError, m_repo->remove(m.id));
    }

    void removes()
    {
        const Medication m = m_repo->create(medication(QStringLiteral("Doliprane")));
        m_repo->remove(m.id);
        QCOMPARE(m_repo->findById(m.id), std::nullopt);
    }

    void listsSortedAndSearches()
    {
        m_repo->create(medication(QStringLiteral("Spasfon")));
        m_repo->create(medication(QStringLiteral("Éfferalgan 500 mg")));
        m_repo->create(medication(QStringLiteral("Doliprane 1000 mg")));
        QCOMPARE(names(m_repo->list()),
                 (QStringList{"Doliprane 1000 mg", "Éfferalgan 500 mg", "Spasfon"}));
        QCOMPARE(names(m_repo->list(QStringLiteral("effer"))), QStringList{"Éfferalgan 500 mg"});
        QCOMPARE(names(m_repo->list(QStringLiteral("MG 1000"))), QStringList{"Doliprane 1000 mg"});
        QVERIFY(m_repo->list(QStringLiteral("aspirine")).empty());
    }
};

QTEST_GUILESS_MAIN(TestMedicationRepository)
#include "tst_medication_repository.moc"

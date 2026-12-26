#include "data/Database.h"
#include "data/Migrator.h"
#include "data/repositories/ConsultationRepository.h"
#include "data/repositories/MedicationRepository.h"
#include "data/repositories/PatientRepository.h"

#include <QTest>

#include <SQLiteCpp/Database.h>
#include <SQLiteCpp/Statement.h>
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
        m_db->connection().exec("DELETE FROM medication"); // the official ones
        m_repo = std::make_unique<data::MedicationRepository>(m_db->connection());
    }

    void cleanup()
    {
        m_repo.reset();
        m_db.reset();
    }

    void takesTheOfficialListOutAndPutsItBack()
    {
        data::Database db(data::Database::inMemory());
        data::Migrator(db.connection()).migrate(data::Migrator::loadFromDirectory());
        data::MedicationRepository repo(db.connection());
        const auto all = static_cast<int>(repo.list().size());
        const QString prescribed = QStringLiteral("Doliprane 1000 mg comprimé");

        repo.create(medication(QStringLiteral("Tisane")));
        Medication renamed = *repo.findByName(QStringLiteral("Zytrex 10 mg comprimé pelliculé"));
        renamed.name = QStringLiteral("Zytrex");
        repo.update(renamed);
        core::Patient patient;
        patient.lastName = QStringLiteral("Benali");
        patient.firstName = QStringLiteral("Fatima");
        const QDate day(2026, 12, 26);
        patient.insertionDate = day;
        core::Consultation consultation;
        consultation.patientId = data::PatientRepository(db.connection()).create(patient, day).id;
        consultation.date = day;
        core::ConsultationLine line;
        line.medicationName = prescribed;
        line.quantity = QStringLiteral("1");
        consultation.lines = {line};
        data::ConsultationRepository consultations(db.connection());
        consultations.create(consultation, day);

        data::OfficialMedications official = repo.official();
        QCOMPARE(official.unused, all - 2);
        QCOMPARE(official.prescribed, 1);
        QVERIFY(!official.removed);

        QCOMPARE(repo.removeOfficial(), all - 2);
        QCOMPARE(names(repo.list()), (QStringList{prescribed, "Tisane", "Zytrex"}));
        official = repo.official();
        QCOMPARE(official.unused, 0);
        QCOMPARE(official.prescribed, 1);
        QVERIFY(official.removed);
        // An update does not bring it back.
        data::Migrator(db.connection()).migrate(data::Migrator::loadFromDirectory());
        QCOMPARE(repo.list().size(), std::size_t(3));

        // One typed meanwhile is not doubled.
        repo.create(medication(QStringLiteral("amlor 5 mg GELULE")));
        QCOMPARE(repo.restoreOfficial(), all - 3);
        QCOMPARE(repo.list().size(), std::size_t(all + 1));
        QVERIFY(!repo.official().removed);
        QCOMPARE(repo.list(QStringLiteral("amlor 5")).size(), std::size_t(1));
        QVERIFY(repo.findByName(QStringLiteral("Zytrex")));
        QCOMPARE(repo.restoreOfficial(), 0);
    }

    void startsWithTheOfficialMedications()
    {
        // A doctor's database from before they were added, with one of them.
        data::Database db(data::Database::inMemory());
        const auto migrations = data::Migrator::loadFromDirectory();
        data::Migrator(db.connection()).migrate({migrations.begin(), migrations.begin() + 6});
        data::MedicationRepository repo(db.connection());
        const Medication mine = repo.create(medication(QStringLiteral("AMLOR 5 mg gelule")));
        data::Migrator(db.connection()).migrate(migrations);

        const std::vector<Medication> all = repo.list();
        QVERIFY(all.size() > 5000);
        QCOMPARE(repo.findById(mine.id), std::optional(mine));
        QCOMPARE(repo.list(QStringLiteral("amlor 5")).size(), std::size_t(1)); // not twice
        QVERIFY(repo.findByName(QStringLiteral("Doliprane 1000 mg comprimé")));
        // Percentages, which the ministry's file holds as 0,02.
        QVERIFY(repo.findByName(QStringLiteral("Fucidine 2 % pommade dermique")));

        // Written by a script: each as the application would have stored it.
        SQLite::Statement rows(db.connection(), "SELECT name, search_text FROM medication");
        while (rows.executeStep()) {
            const Medication m = medication(QString::fromStdString(rows.getColumn(0).getString()));
            QCOMPARE(core::normalized(m).name, m.name);
            QCOMPARE(QString::fromStdString(rows.getColumn(1).getString()), core::searchText(m));
        }
    }

    // A later list holds most of the same medications again.
    void keepsARenamedMedicationWhenTheListComesAgain()
    {
        data::Database db(data::Database::inMemory());
        const auto migrations = data::Migrator::loadFromDirectory();
        data::Migrator(db.connection()).migrate(migrations);
        data::MedicationRepository repo(db.connection());
        Medication amlor = *repo.findByName(QStringLiteral("Amlor 5 mg gélule"));
        amlor.name = QStringLiteral("Amlor cinq");
        amlor = repo.update(amlor);
        const std::size_t count = repo.list().size();

        db.connection().exec(migrations.at(6).sql);
        QCOMPARE(repo.findById(amlor.id), std::optional(amlor));
        QCOMPARE(repo.list().size(), count);
    }

    void findsFirstWhatStartsWithTheSearch()
    {
        for (const char* name : {"Aerrane par vapeur", "Paralgan 500mg", "Coparalgan 400 mg",
                                 "Paracétamol 1000 mg comprimé"}) {
            m_repo->create(medication(QString::fromUtf8(name)));
        }
        QCOMPARE(names(m_repo->list(QStringLiteral("par"))),
                 (QStringList{"Paracétamol 1000 mg comprimé", "Paralgan 500mg",
                              "Aerrane par vapeur", "Coparalgan 400 mg"}));
    }

    void findsADoseWithOrWithoutItsSpace()
    {
        m_repo->create(medication(QStringLiteral("Amlor 5 mg gélule")));
        m_repo->create(medication(QStringLiteral("Amlor 10mg")));
        const auto find = [&](const char* text) {
            return names(m_repo->list(QString::fromUtf8(text)));
        };
        QCOMPARE(find("amlor 5mg"), QStringList{"Amlor 5 mg gélule"});
        QCOMPARE(find("amlor 5 mg"), QStringList{"Amlor 5 mg gélule"});
        QCOMPARE(find("amlor 10mg"), QStringList{"Amlor 10mg"});
        QCOMPARE(find("amlor 10 mg"), QStringList{"Amlor 10mg"});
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

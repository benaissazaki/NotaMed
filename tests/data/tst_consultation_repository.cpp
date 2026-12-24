#include "data/Database.h"
#include "data/Migrator.h"
#include "data/repositories/ConsultationRepository.h"
#include "data/repositories/MedicationRepository.h"
#include "data/repositories/PatientRepository.h"

#include <QTest>

#include <SQLiteCpp/Database.h>
#include <memory>

using namespace notamed;
using core::Consultation;
using core::ConsultationLine;
using core::ConsultationProblem;

namespace {

const QDate kToday(2026, 12, 10);

ConsultationLine line(const QString& name, const QString& quantity)
{
    return {.medicationId = {}, .medicationName = name, .quantity = quantity, .duration = {}};
}

QStringList medicationNames(const Consultation& c)
{
    QStringList names;
    for (const ConsultationLine& l : c.lines) {
        names << l.medicationName + u'|' + l.quantity;
    }
    return names;
}

} // namespace

class TestConsultationRepository : public QObject
{
    Q_OBJECT

    std::unique_ptr<data::Database> m_db;
    std::unique_ptr<data::PatientRepository> m_patients;
    std::unique_ptr<data::MedicationRepository> m_medications;
    std::unique_ptr<data::ConsultationRepository> m_repo;
    QUuid m_patientId;

    Consultation consultation(const QDate& date, std::vector<ConsultationLine> lines = {})
    {
        Consultation c;
        c.patientId = m_patientId;
        c.date = date;
        c.lines = std::move(lines);
        return c;
    }

private slots:
    void init()
    {
        m_db = std::make_unique<data::Database>(data::Database::inMemory());
        data::Migrator(m_db->connection()).migrate(data::Migrator::loadFromDirectory());
        m_db->connection().exec("DELETE FROM medication"); // the official ones
        m_patients = std::make_unique<data::PatientRepository>(m_db->connection());
        m_medications = std::make_unique<data::MedicationRepository>(m_db->connection());
        m_repo = std::make_unique<data::ConsultationRepository>(m_db->connection());

        core::Patient p;
        p.lastName = QStringLiteral("Benali");
        p.firstName = QStringLiteral("Fatima");
        p.insertionDate = kToday;
        m_patientId = m_patients->create(p, kToday).id;
    }

    void cleanup()
    {
        m_repo.reset();
        m_medications.reset();
        m_patients.reset();
        m_db.reset();
    }

    void listsTheRecentOnesOfAllPatients()
    {
        core::Patient p;
        p.lastName = QStringLiteral("Zerrouki");
        p.firstName = QStringLiteral("Amine");
        p.insertionDate = kToday;
        const QUuid amine = m_patients->create(p, kToday).id;

        m_repo->create(consultation(kToday.addDays(-5)), kToday);
        Consultation latest = consultation(kToday);
        latest.patientId = amine;
        latest.symptoms = QStringLiteral("Toux");
        latest.diseases = QStringLiteral("Grippe");
        m_repo->create(latest, kToday);
        m_repo->create(consultation(kToday.addDays(-1)), kToday); // written last, not the latest

        const auto recent = m_repo->recent(2);
        QCOMPARE(recent.size(), std::size_t(2));
        QCOMPARE(recent[0].patientId, amine);
        QCOMPARE(recent[0].lastName, QStringLiteral("Zerrouki"));
        QCOMPARE(recent[0].firstName, QStringLiteral("Amine"));
        QCOMPARE(recent[0].date, kToday);
        QCOMPARE(recent[0].symptoms, QStringLiteral("Toux"));
        QCOMPARE(recent[0].diseases, QStringLiteral("Grippe"));
        QCOMPARE(recent[1].patientId, m_patientId);
        QCOMPARE(recent[1].date, kToday.addDays(-1));
    }

    void createsWithExistingAndNewMedications()
    {
        core::Medication doliprane;
        doliprane.name = QStringLiteral("Doliprane 1000 mg");
        const QUuid dolipraneId = m_medications->create(doliprane).id;

        Consultation input = consultation(
            kToday, {line(QStringLiteral(" doliprane 1000 MG "), QStringLiteral("2 comprimés")),
                     line(QStringLiteral("Spasfon"), {}), line({}, {})});
        input.symptoms = QStringLiteral("Fièvre, toux");
        input.diseases = QStringLiteral("Grippe");
        const Consultation stored = m_repo->create(input, kToday);

        QVERIFY(!stored.id.isNull());
        QCOMPARE(stored.symptoms, input.symptoms);
        QCOMPARE(stored.diseases, input.diseases);
        // The existing medication is used under its own name; Spasfon is added.
        QCOMPARE(medicationNames(stored),
                 (QStringList{"Doliprane 1000 mg|2 comprimés", "Spasfon|"}));
        QCOMPARE(stored.lines[0].medicationId, dolipraneId);
        QCOMPARE(m_medications->list().size(), std::size_t(2));
        QCOMPARE(m_repo->findById(stored.id), std::optional(stored));
    }

    void rejectsInvalidAndAddsNothing()
    {
        Consultation input = consultation(kToday.addDays(1), {line(QStringLiteral("Spasfon"), {})});
        try {
            m_repo->create(input, kToday);
            QFAIL("expected InvalidConsultationError");
        } catch (const data::InvalidConsultationError& e) {
            QCOMPARE(e.problems(), std::vector{ConsultationProblem::DateInFuture});
        }
        QVERIFY(m_medications->list().empty());
        QVERIFY(m_repo->listForPatient(m_patientId).empty());
    }

    void rollsBackWhenThePatientIsUnknown()
    {
        Consultation input = consultation(kToday, {line(QStringLiteral("Spasfon"), {})});
        input.patientId = QUuid::createUuidV7();
        QVERIFY_THROWS_EXCEPTION(data::DataError, m_repo->create(input, kToday));
        QVERIFY(m_medications->list().empty()); // the new medication went with it
    }

    void updatesAndReplacesLines()
    {
        Consultation c = m_repo->create(
            consultation(kToday, {line(QStringLiteral("Spasfon"), QStringLiteral("1")),
                                  line(QStringLiteral("Smecta"), QStringLiteral("3 sachets"))}),
            kToday);
        c.diseases = QStringLiteral("Gastro-entérite");
        c.lines = {line(QStringLiteral("Smecta"), QStringLiteral("2 sachets"))};
        const Consultation updated = m_repo->update(c, kToday);
        QCOMPARE(updated.diseases, c.diseases);
        QCOMPARE(medicationNames(updated), QStringList{"Smecta|2 sachets"});
        QCOMPARE(updated.createdAt, c.createdAt);
    }

    void listsNewestFirstWithLines()
    {
        m_repo->create(consultation(QDate(2026, 1, 5), {line(QStringLiteral("Spasfon"), {})}),
                       kToday);
        m_repo->create(consultation(QDate(2026, 6, 1)), kToday);
        m_repo->create(consultation(QDate(2025, 3, 2), {line(QStringLiteral("Smecta"), {}),
                                                        line(QStringLiteral("Spasfon"), {})}),
                       kToday);
        const auto list = m_repo->listForPatient(m_patientId);
        QCOMPARE(list.size(), std::size_t(3));
        QCOMPARE(list[0].date, QDate(2026, 6, 1));
        QVERIFY(list[0].lines.empty());
        QCOMPARE(medicationNames(list[1]), QStringList{"Spasfon|"});
        QCOMPARE(medicationNames(list[2]), (QStringList{"Smecta|", "Spasfon|"}));
    }

    void removes()
    {
        const Consultation c =
            m_repo->create(consultation(kToday, {line(QStringLiteral("Spasfon"), {})}), kToday);
        m_repo->remove(c.id);
        QCOMPARE(m_repo->findById(c.id), std::nullopt);
        QVERIFY_THROWS_EXCEPTION(data::NotFoundError, m_repo->remove(c.id));
        m_medications->remove(m_medications->list().front().id); // no longer in use
    }

    void deletingThePatientDeletesTheirConsultations()
    {
        const Consultation c =
            m_repo->create(consultation(kToday, {line(QStringLiteral("Spasfon"), {})}), kToday);
        m_patients->remove(m_patientId);
        QCOMPARE(m_repo->findById(c.id), std::nullopt);
    }

    void medicationInUseCannotBeDeleted()
    {
        m_repo->create(consultation(kToday, {line(QStringLiteral("Spasfon"), {})}), kToday);
        const QUuid spasfon = m_medications->list().front().id;
        try {
            m_medications->remove(spasfon);
            QFAIL("expected InvalidMedicationError");
        } catch (const data::InvalidMedicationError& e) {
            QCOMPARE(e.problems(), std::vector{core::MedicationProblem::InUse});
        }
        // Renaming it is fine, and the consultation follows.
        core::Medication renamed = *m_medications->findById(spasfon);
        renamed.name = QStringLiteral("Spasfon Lyoc");
        m_medications->update(renamed);
        QCOMPARE(m_repo->listForPatient(m_patientId).front().lines.front().medicationName,
                 QStringLiteral("Spasfon Lyoc"));
    }

    void findsMedicationsByName()
    {
        core::Medication m;
        m.name = QStringLiteral("Éfferalgan");
        const QUuid id = m_medications->create(m).id;
        QCOMPARE(m_medications->findByName(QStringLiteral("  efferalgan ")).value().id, id);
        QCOMPARE(m_medications->findByName(QStringLiteral("aspirine")), std::nullopt);
        QCOMPARE(m_medications->findOrCreate(QStringLiteral("EFFERALGAN")).id, id);
        QCOMPARE(m_medications->findOrCreate(QStringLiteral("Aspirine")).name,
                 QStringLiteral("Aspirine"));
        QCOMPARE(m_medications->list().size(), std::size_t(2));
    }
};

QTEST_GUILESS_MAIN(TestConsultationRepository)
#include "tst_consultation_repository.moc"

#include "data/Database.h"
#include "data/Migrator.h"
#include "data/repositories/ConsultationRepository.h"
#include "data/repositories/PatientRepository.h"
#include "import/Csv.h"
#include "import/Importer.h"

#include <QTest>

using namespace notamed;

namespace {

const QDate kToday(2026, 12, 20);

const QByteArray kPatients =
    "ref,last_name,first_name,birth_date,address,phone,insertion_date\n"
    "p1,Benaïssa,Amel,1980-05-02,\"1 rue A\nAlger\",0555 12 34 56,2020-01-15\n"
    "p2,Kaci,Yanis,,,,\n"
    "p3,,Nobody,,,,2020-01-01\n"
    "p4,Bad,Date,02/05/1980,,,2020-01-01\n";

const QByteArray kConsultations =
    "patient_ref,date,symptoms,diseases,medications\n"
    "p1,2024-03-01,fièvre,grippe,\"Doliprane 1g|1 comprimé matin et soir;Zzz Nouveau|1|5 jours\"\n"
    "p2,2023-02-10,toux,,\n"
    "p2,2024-02-10,toux,,\n"
    "p9,2024-01-01,x,y,\n"
    "p1,2099-01-01,x,y,\n"
    "p1,not a date,x,y,\n";

std::unique_ptr<data::Database> migrated()
{
    auto db = std::make_unique<data::Database>(data::Database::inMemory());
    data::Migrator(db->connection()).migrate(data::Migrator::loadFromDirectory());
    db->connection().exec("DELETE FROM medication");
    return db;
}

} // namespace

class TestImporter : public QObject
{
    Q_OBJECT

private slots:
    void importsAndReportsRejectedRows()
    {
        auto db = migrated();
        db->connection().exec(
            "INSERT INTO medication (id, name, search_text, created_at, updated_at) VALUES "
            "('0190f3a0-0000-7000-8000-000000000001','DOLIPRANE 1G','doliprane "
            "1g','2026-01-01T00:00:00.000Z',"
            "'2026-01-01T00:00:00.000Z')");
        const auto report = import::importCsv(*db, kPatients, kConsultations, kToday);

        QCOMPARE(report.patients, 2);
        QCOMPARE(report.consultations, 3);
        QCOMPARE(report.medicationsAdded, 1); // Doliprane was known
        QCOMPARE(report.errors.size(), 5);
        QVERIFY(report.errors.join('\n').contains("MissingLastName"));

        data::PatientRepository patients(db->connection());
        const auto all = patients.list();
        QCOMPARE(all.size(), std::size_t(2));
        const auto kaci = patients.list("kaci").front();
        // No insertion date: that of the earliest consultation.
        QCOMPARE(kaci.insertionDate, QDate(2023, 2, 10));
        const auto amel = patients.list("amel").front();
        QCOMPARE(amel.address, QStringLiteral("1 rue A\nAlger"));

        data::ConsultationRepository consultations(db->connection());
        const auto list = consultations.listForPatient(amel.id);
        QCOMPARE(list.size(), std::size_t(1));
        QCOMPARE(list[0].lines.size(), std::size_t(2));
        QCOMPARE(list[0].lines[0].quantity, QStringLiteral("1 comprimé matin et soir"));
        QCOMPARE(list[0].lines[1].duration, QStringLiteral("5 jours"));
    }

    void errorsNeverHoldPatientData()
    {
        auto db = migrated();
        const auto report = import::importCsv(*db, kPatients, kConsultations, kToday);
        QVERIFY(!report.errors.join('\n').contains("Kaci"));
    }

    void futureConsultationDoesNotLoseThePatient()
    {
        auto db = migrated();
        const auto report = import::importCsv(
            *db, "ref,last_name,first_name,birth_date,address,phone,insertion_date\np1,A,B,,,,\n",
            "patient_ref,date,symptoms,diseases,medications\np1,2099-01-01,x,y,\n", kToday);
        QCOMPARE(report.patients, 1);
        QCOMPARE(report.consultations, 0);
        QCOMPARE(report.errors.size(), 1);
        QVERIFY(report.errors[0].contains("DateInFuture"));
    }

    void repeatedRefIsReportedAndItsConsultationsNotFiled()
    {
        auto db = migrated();
        const auto report = import::importCsv(
            *db,
            "ref,last_name,first_name,birth_date,address,phone,insertion_date\n"
            "p1,A,B,,,,2020-01-01\np1,C,D,,,,2020-01-01\n",
            "patient_ref,date,symptoms,diseases,medications\np1,2024-01-01,x,y,\n", kToday);
        QCOMPARE(report.patients, 1);
        QCOMPARE(report.consultations, 0);
        QCOMPARE(report.errors.size(), 2);
    }

    void refOfARejectedRowCannotBeReused()
    {
        auto db = migrated();
        const auto report = import::importCsv(
            *db,
            "ref,last_name,first_name,birth_date,address,phone,insertion_date\n"
            "p1,,Amel,,,,2020-01-01\np1,Kaci,Yanis,,,,2020-01-01\n",
            "patient_ref,date,symptoms,diseases,medications\np1,2024-01-01,x,y,\n", kToday);
        QCOMPARE(report.consultations, 0); // not filed under the wrong person
        QVERIFY(report.errors.join('\n').contains("several patients"));
    }

    void aDatabaseFailureUndoesEverything()
    {
        auto db = migrated();
        // The second consultation's medication cannot be stored.
        db->connection().exec("CREATE TRIGGER boom BEFORE INSERT ON consultation_medication "
                              "WHEN NEW.quantity = 'boom' BEGIN SELECT RAISE(ABORT, 'boom'); END");
        QVERIFY_THROWS_EXCEPTION(
            notamed::data::DataError,
            (void)import::importCsv(
                *db, kPatients,
                "patient_ref,date,symptoms,diseases,medications\n"
                "p1,2024-03-01,a,b,Doliprane|1\np1,2024-03-02,a,b,Doliprane|boom\n",
                kToday));
        const auto state = db->state();
        QCOMPARE(state.patients, 0);
        QCOMPARE(state.consultations, 0);
        QCOMPARE(state.medications, 0);
    }

    void csvErrorsNameTheFile()
    {
        auto db = migrated();
        try {
            (void)import::importCsv(*db, "a\n\"open", {}, kToday);
            QFAIL("no error");
        } catch (const import::CsvError& e) {
            QVERIFY(QString(e.what()).startsWith("patients.csv"));
        }
    }

    void missingColumnThrows()
    {
        auto db = migrated();
        QVERIFY_THROWS_EXCEPTION(import::CsvError,
                                 import::importCsv(*db, "ref,last_name\n", {}, kToday));
    }

    void consultationsAreOptional()
    {
        auto db = migrated();
        const auto report = import::importCsv(*db, kPatients, {}, kToday);
        QCOMPARE(report.patients, 2);
        QCOMPARE(report.consultations, 0);
    }
};

QTEST_GUILESS_MAIN(TestImporter)
#include "tst_importer.moc"

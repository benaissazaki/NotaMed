#include "core/domain/Patient.h"

#include <QTest>

#include <algorithm>

using namespace notamed::core;

namespace {

const QDate kToday(2026, 12, 10);

Patient valid()
{
    Patient p;
    p.lastName = QStringLiteral("Benali");
    p.firstName = QStringLiteral("Fatima");
    p.birthDate = QDate(1950, 3, 12);
    p.phone = QStringLiteral("0555 12 34 56");
    p.insertionDate = kToday;
    return p;
}

bool has(const std::vector<PatientProblem>& problems, PatientProblem problem)
{
    return std::ranges::find(problems, problem) != problems.end();
}

} // namespace

class TestPatient : public QObject
{
    Q_OBJECT

private slots:
    void normalizesSpaces()
    {
        Patient p = valid();
        p.lastName = QStringLiteral("  Ben   Ali ");
        p.firstName = QStringLiteral(" Fatima\t");
        p.address = QStringLiteral("\n 12 rue Didouche\nAlger \n");
        p.phone = QStringLiteral(" 0555  12 34 56 ");
        const Patient n = normalized(p);
        QCOMPARE(n.lastName, QStringLiteral("Ben Ali"));
        QCOMPARE(n.firstName, QStringLiteral("Fatima"));
        QCOMPARE(n.address, QStringLiteral("12 rue Didouche\nAlger"));
        QCOMPARE(n.phone, QStringLiteral("0555 12 34 56"));
    }

    void acceptsValidPatient()
    {
        QVERIFY(validate(valid(), kToday).empty());

        Patient minimal;
        minimal.lastName = QStringLiteral("B");
        minimal.firstName = QStringLiteral("F");
        minimal.insertionDate = kToday;
        QVERIFY(validate(minimal, kToday).empty()); // birth date and phone are optional
    }

    void requiresNames()
    {
        Patient p = valid();
        p.lastName.clear();
        p.firstName.clear();
        const auto problems = validate(p, kToday);
        QVERIFY(has(problems, PatientProblem::MissingLastName));
        QVERIFY(has(problems, PatientProblem::MissingFirstName));
    }

    void checksDates()
    {
        Patient p = valid();
        p.birthDate = kToday.addDays(1);
        QVERIFY(has(validate(p, kToday), PatientProblem::BirthDateInFuture));
        p.birthDate = QDate(1895, 1, 1);
        QVERIFY(has(validate(p, kToday), PatientProblem::BirthDateTooOld));
        p.birthDate = kToday; // a newborn
        QVERIFY(validate(p, kToday).empty());

        p.insertionDate = QDate();
        QVERIFY(has(validate(p, kToday), PatientProblem::MissingInsertionDate));
        p.insertionDate = kToday.addDays(1);
        QVERIFY(has(validate(p, kToday), PatientProblem::InsertionDateInFuture));
    }

    void checksPhone_data()
    {
        QTest::addColumn<QString>("phone");
        QTest::addColumn<bool>("ok");
        QTest::newRow("spaces") << "0555 12 34 56" << true;
        QTest::newRow("international") << "+213 (0)555-12.34.56" << true;
        QTest::newRow("letters") << "0555 12 AB" << false;
        QTest::newRow("plus inside") << "0555+123456" << false;
        QTest::newRow("too short") << "12 34" << false;
    }

    void checksPhone()
    {
        QFETCH(QString, phone);
        QFETCH(bool, ok);
        Patient p = valid();
        p.phone = phone;
        QCOMPARE(!has(validate(p, kToday), PatientProblem::InvalidPhone), ok);
    }

    void searchTextHoldsNameBirthDateAndPhoneDigits()
    {
        Patient p = valid();
        p.lastName = QStringLiteral("Bénali");
        QCOMPARE(searchText(p), QStringLiteral("benali fatima 12/03/1950 0555123456"));
    }

    void splitsSearchWords()
    {
        QCOMPARE(searchWords(u"  Bénali  FATIMA "), (QStringList{"benali", "fatima"}));
        QCOMPARE(searchWords(u"05.55.12-34 (0)56"), (QStringList{"05551234", "056"}));
        QCOMPARE(searchWords(u"12/03/1950"), QStringList{"12/03/1950"}); // dates stay
        QCOMPARE(searchWords(u"-"), QStringList{"-"});                   // no digits: left alone
        QVERIFY(searchWords(u"   ").isEmpty());
    }

    void computesAge()
    {
        QCOMPARE(ageOn(QDate(1950, 3, 12), kToday), 76);
        QCOMPARE(ageOn(QDate(1950, 12, 10), kToday), 76); // birthday today
        QCOMPARE(ageOn(QDate(1950, 12, 11), kToday), 75); // birthday tomorrow
        QCOMPARE(ageOn(QDate(), kToday), -1);
    }
};

QTEST_GUILESS_MAIN(TestPatient)
#include "tst_patient.moc"

#include "core/domain/Medication.h"

#include <QTest>

using namespace cabinet::core;

class TestMedication : public QObject
{
    Q_OBJECT

private slots:
    void normalizesSpaces()
    {
        Medication m;
        m.name = QStringLiteral("  Doliprane   1000 mg ");
        QCOMPARE(normalized(m).name, QStringLiteral("Doliprane 1000 mg"));
    }

    void requiresName()
    {
        Medication m;
        QCOMPARE(validate(m), std::vector{MedicationProblem::MissingName});
        m.name = QStringLiteral("Doliprane");
        QVERIFY(validate(m).empty());
    }

    void searchTextIgnoresCaseAndAccents()
    {
        Medication a;
        a.name = QStringLiteral("Éfferalgan");
        Medication b;
        b.name = QStringLiteral("efferalgan");
        QCOMPARE(searchText(a), searchText(b));
    }
};

QTEST_GUILESS_MAIN(TestMedication)
#include "tst_medication.moc"

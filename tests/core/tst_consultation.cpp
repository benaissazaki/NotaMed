#include "core/domain/Consultation.h"

#include <QTest>

using namespace notamed::core;

namespace {

const QDate kToday(2026, 12, 10);

ConsultationLine line(const QString& name, const QString& quantity)
{
    return {.medicationId = {}, .medicationName = name, .quantity = quantity, .duration = {}};
}

} // namespace

class TestConsultation : public QObject
{
    Q_OBJECT

private slots:
    void normalizesTextsAndDropsEmptyLines()
    {
        Consultation c;
        c.symptoms = QStringLiteral("  Fièvre\nToux \n");
        c.diseases = QStringLiteral(" Grippe ");
        c.lines = {line(QStringLiteral(" Doliprane  1000 mg "), QStringLiteral(" 2  comprimés ")),
                   line(QStringLiteral("  "), QStringLiteral(" ")),
                   line(QStringLiteral("Spasfon"), {})};
        const Consultation n = normalized(c);
        QCOMPARE(n.symptoms, QStringLiteral("Fièvre\nToux"));
        QCOMPARE(n.diseases, QStringLiteral("Grippe"));
        QCOMPARE(n.lines.size(), std::size_t(2));
        QCOMPARE(n.lines[0],
                 line(QStringLiteral("Doliprane 1000 mg"), QStringLiteral("2 comprimés")));
        QCOMPARE(n.lines[1], line(QStringLiteral("Spasfon"), QString()));
    }

    void acceptsAConsultationWithOnlyADate()
    {
        Consultation c;
        c.date = kToday;
        QVERIFY(validate(c, kToday).empty());
    }

    void checksDate()
    {
        Consultation c;
        QCOMPARE(validate(c, kToday), std::vector{ConsultationProblem::MissingDate});
        c.date = kToday.addDays(1);
        QCOMPARE(validate(c, kToday), std::vector{ConsultationProblem::DateInFuture});
    }

    void durationIsCleanedAndNeedsAMedication()
    {
        Consultation c;
        c.date = QDate(2026, 1, 1);
        c.lines = {
            {.medicationId = {}, .medicationName = {}, .quantity = {}, .duration = " 5  jours "}};
        c = normalized(c);
        QCOMPARE(c.lines.size(), std::size_t(1));
        QCOMPARE(c.lines[0].duration, QStringLiteral("5 jours"));
        QVERIFY(!validate(c, QDate(2026, 1, 1)).empty());
    }

    void requiresAMedicationForAQuantity()
    {
        Consultation c;
        c.date = kToday;
        c.lines = {line({}, QStringLiteral("2 comprimés"))};
        QCOMPARE(validate(normalized(c), kToday),
                 std::vector{ConsultationProblem::LineWithoutMedication});
    }
};

QTEST_GUILESS_MAIN(TestConsultation)
#include "tst_consultation.moc"

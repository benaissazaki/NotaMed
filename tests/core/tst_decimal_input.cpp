#include "core/money/DecimalInput.h"

#include <QTest>

using namespace notamed::core;

class TestDecimalInput : public QObject
{
    Q_OBJECT

private slots:
    void parses_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<int>("decimals");
        QTest::addColumn<qint64>("expected");
        QTest::newRow("integer") << "150000" << 2 << qint64(15000000);
        QTest::newRow("comma") << "1500,5" << 2 << qint64(150050);
        QTest::newRow("dot") << "1500.50" << 2 << qint64(150050);
        QTest::newRow("spaces") << " 150 000,00 " << 2 << qint64(15000000);
        QTest::newRow("no-break spaces") << "150 000 000" << 2 << qint64(15000000000);
        QTest::newRow("trailing separator") << "12," << 2 << qint64(1200);
        QTest::newRow("leading zeros") << "007" << 0 << qint64(7);
        QTest::newRow("quantity") << "1,5" << 3 << qint64(1500);
        QTest::newRow("thousandth") << "0,001" << 3 << qint64(1);
        QTest::newRow("zero") << "0" << 2 << qint64(0);
    }

    void parses()
    {
        QFETCH(QString, text);
        QFETCH(int, decimals);
        QFETCH(qint64, expected);
        QCOMPARE(parseDecimal(text, decimals), std::optional(expected));
    }

    void rejects_data()
    {
        QTest::addColumn<QString>("text");
        QTest::newRow("empty") << "";
        QTest::newRow("blank") << "  ";
        QTest::newRow("letters") << "12a";
        QTest::newRow("negative") << "-5";
        QTest::newRow("too many decimals") << "1,234";
        QTest::newRow("two separators") << "1,2,3";
        QTest::newRow("only separator") << ",";
        QTest::newRow("too large") << "99999999999999";
    }

    void rejects()
    {
        QFETCH(QString, text);
        QCOMPARE(parseDecimal(text, 2), std::nullopt);
    }

    void formats()
    {
        QCOMPARE(formatDecimal(15000000, 2), QStringLiteral("150000"));
        QCOMPARE(formatDecimal(150050, 2), QStringLiteral("1500,5"));
        QCOMPARE(formatDecimal(150005, 2), QStringLiteral("1500,05"));
        QCOMPARE(formatDecimal(1500, 3), QStringLiteral("1,5"));
        QCOMPARE(formatDecimal(1, 3), QStringLiteral("0,001"));
        QCOMPARE(formatDecimal(0, 2), QStringLiteral("0"));
        QCOMPARE(formatDecimal(-250, 2), QStringLiteral("-2,5"));
    }

    void roundTrips()
    {
        for (const qint64 value :
             {qint64(0), qint64(1), qint64(99), qint64(100000), qint64(123456789)}) {
            QCOMPARE(parseDecimal(formatDecimal(value, 2), 2), std::optional(value));
        }
    }
};

QTEST_GUILESS_MAIN(TestDecimalInput)
#include "tst_decimal_input.moc"

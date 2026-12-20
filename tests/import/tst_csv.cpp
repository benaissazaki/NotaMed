#include "import/Csv.h"

#include <QTest>

using namespace notamed::import;

class TestCsv : public QObject
{
    Q_OBJECT

private slots:
    void readsRowsAndHeader()
    {
        const CsvTable t = parseCsv("a,b\n1,2\n3,4\n");
        QCOMPARE(t.header, (QStringList{"a", "b"}));
        QCOMPARE(t.rows.size(), std::size_t(2));
        QCOMPARE(t.rows[1], (QStringList{"3", "4"}));
    }

    void quotesCommasAndNewlines()
    {
        const CsvTable t = parseCsv("a,b\r\n\"x, \"\"y\"\"\",\"line1\nline2\"\r\n");
        QCOMPARE(t.rows.size(), std::size_t(1));
        QCOMPARE(t.rows[0][0], QStringLiteral("x, \"y\""));
        QCOMPARE(t.rows[0][1], QStringLiteral("line1\nline2"));
    }

    void bomBlankLinesAndShortRows()
    {
        const CsvTable t = parseCsv("\xEF\xBB\xBF"
                                    "a,b,c\n\n1,2\n\"\",x,y");
        QCOMPARE(t.header.first(), QStringLiteral("a"));
        QCOMPARE(t.rows.size(), std::size_t(2));
        QCOMPARE(t.rows[0], (QStringList{"1", "2", ""}));
        QCOMPARE(t.rows[1], (QStringList{"", "x", "y"}));
    }

    void accentsAndColumnLookup()
    {
        const CsvTable t = parseCsv("Nom,Prénom\nBen,Zaki\n");
        QCOMPARE(t.column("nom"), 0);
        QCOMPARE(t.column("missing"), -1);
        QCOMPARE(t.rows[0][0], QStringLiteral("Ben"));
        QCOMPARE(t.header[1], QStringLiteral("Prénom"));
    }

    void notUtf8IsRefused()
    {
        QVERIFY_THROWS_EXCEPTION(CsvError, (void)parseCsv("a\nKa\xe9\n")); // Windows-1252
    }

    void quoteInsideAnUnquotedCellIsText()
    {
        const CsvTable t = parseCsv("a,b\n12 rue \"X\",y\n");
        QCOMPARE(t.rows[0][0], QStringLiteral("12 rue \"X\""));
        QCOMPARE(t.rows[0][1], QStringLiteral("y"));
    }

    void errors()
    {
        QVERIFY_THROWS_EXCEPTION(CsvError, (void)parseCsv("a,b\n\"open"));
        QVERIFY_THROWS_EXCEPTION(CsvError, (void)parseCsv(""));
    }
};

QTEST_GUILESS_MAIN(TestCsv)
#include "tst_csv.moc"

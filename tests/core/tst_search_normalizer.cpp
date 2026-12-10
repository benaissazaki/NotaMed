#include "core/text/SearchNormalizer.h"

#include <QTest>

using cabinet::core::initialOf;
using cabinet::core::normalizeForSearch;

class TestSearchNormalizer : public QObject
{
    Q_OBJECT

private slots:
    void givesInitials()
    {
        QCOMPARE(initialOf(normalizeForSearch(u"Éric")), QStringLiteral("E"));
        QCOMPARE(initialOf(u"5-fu"), QStringLiteral("#"));
        QCOMPARE(initialOf(u""), QStringLiteral("#"));
    }

    void foldsLatinText()
    {
        QCOMPARE(normalizeForSearch(u"  Éric   DUPONT "), QStringLiteral("eric dupont"));
        QCOMPARE(normalizeForSearch(u"Çağrı Öztürk"), QStringLiteral("cagri ozturk"));
    }

    void normalizesArabicText()
    {
        QCOMPARE(normalizeForSearch(u"أحمد"), normalizeForSearch(u"احمد"));
        QCOMPARE(normalizeForSearch(u"إسماعيل"), normalizeForSearch(u"اسماعيل"));
        QCOMPARE(normalizeForSearch(u"آمنة"), normalizeForSearch(u"امنه"));
        QCOMPARE(normalizeForSearch(u"مُصْطَفَى"), normalizeForSearch(u"مصطفي"));
        QCOMPARE(normalizeForSearch(u"شـركة"), normalizeForSearch(u"شركه"));
        QCOMPARE(normalizeForSearch(u"مؤسسة"), normalizeForSearch(u"موسسه"));
    }

    void normalizesArabicIndicDigits()
    {
        QCOMPARE(normalizeForSearch(u"٠٥٥١ ۲۳"), QStringLiteral("0551 23"));
    }
};

QTEST_APPLESS_MAIN(TestSearchNormalizer)
#include "tst_search_normalizer.moc"

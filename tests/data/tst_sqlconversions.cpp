#include "data/Database.h"
#include "data/SqlConversions.h"

#include <QTest>
#include <QTimeZone>

#include <SQLiteCpp/Statement.h>

using notamed::data::Database;
namespace sql = notamed::data::sql;

class TestSqlConversions : public QObject
{
    Q_OBJECT

private:
    // Writes a value through SQLite and reads it back.
    template <typename T, typename Read>
    static auto roundTrip(const T& value, Read read)
    {
        Database db(Database::inMemory());
        auto& c = db.connection();
        c.exec("CREATE TABLE t (v TEXT)");

        SQLite::Statement insert(c, "INSERT INTO t (v) VALUES (?)");
        insert.bind(1, sql::toSql(value));
        insert.exec();

        SQLite::Statement select(c, "SELECT v FROM t");
        [[maybe_unused]] const bool hasRow = select.executeStep();
        return read(select.getColumn(0));
    }

private slots:
    void stringRoundTripsUnicode()
    {
        const QString value = QStringLiteral("مقاول ذاتي — Éric");
        QCOMPARE(roundTrip(value, sql::toQString), value);
    }

    void uuidRoundTrips()
    {
        const QUuid value = QUuid::createUuidV7();
        QCOMPARE(roundTrip(value, sql::toUuid), value);
        QVERIFY(!sql::toSql(value).starts_with('{'));
    }

    void dateRoundTrips()
    {
        const QDate value(2026, 11, 14);
        QCOMPARE(sql::toSql(value), "2026-11-14");
        QCOMPARE(roundTrip(value, sql::toDate), value);
    }

    void dateTimeIsStoredAsUtc()
    {
        const QDateTime local(QDate(2026, 11, 14), QTime(18, 30, 0, 250),
                              QTimeZone::fromSecondsAheadOfUtc(3600));
        QCOMPARE(sql::toSql(local), "2026-11-14T17:30:00.250Z");

        const QDateTime read = roundTrip(local, sql::toDateTime);
        QCOMPARE(read, local);
        QCOMPARE(read.timeSpec(), Qt::UTC);
    }

    void nullReadsAsNullValues()
    {
        Database db(Database::inMemory());
        SQLite::Statement select(db.connection(), "SELECT NULL");
        QVERIFY(select.executeStep());

        QVERIFY(sql::toQString(select.getColumn(0)).isNull());
        QVERIFY(sql::toUuid(select.getColumn(0)).isNull());
        QVERIFY(!sql::toDate(select.getColumn(0)).isValid());
        QVERIFY(!sql::toDateTime(select.getColumn(0)).isValid());
    }
};

QTEST_GUILESS_MAIN(TestSqlConversions)
#include "tst_sqlconversions.moc"

#include "data/Database.h"
#include "data/Migrator.h"
#include "data/repositories/PracticeRepository.h"

#include <QTest>

#include <memory>

using namespace notamed;

class TestPracticeRepository : public QObject
{
    Q_OBJECT

    std::unique_ptr<data::Database> m_db;
    std::unique_ptr<data::PracticeRepository> m_repo;

private slots:
    void init()
    {
        m_db = std::make_unique<data::Database>(data::Database::inMemory());
        data::Migrator(m_db->connection()).migrate(data::Migrator::loadFromDirectory());
        m_repo = std::make_unique<data::PracticeRepository>(m_db->connection());
    }

    void cleanup()
    {
        m_repo.reset();
        m_db.reset();
    }

    void defaultsBeforeTheFirstSave() { QCOMPARE(m_repo->get(), core::Practice{}); }

    void savesAndUpdates()
    {
        core::Practice p;
        p.doctorName = QStringLiteral("  Dr Karim   Haddad ");
        p.specialty = QStringLiteral("Médecine générale");
        p.orderNumber = QStringLiteral("  16/4521 ");
        p.address = QStringLiteral("12 rue Didouche Mourad\nAlger\n");
        p.phone = QStringLiteral("023 45 67 89");
        p.logoFile = QStringLiteral("0193b2c4-logo.png");
        const core::Practice stored = m_repo->save(p);
        QCOMPARE(stored.doctorName, QStringLiteral("Dr Karim Haddad"));
        QCOMPARE(stored.address, QStringLiteral("12 rue Didouche Mourad\nAlger"));
        QCOMPARE(m_repo->get(), stored);

        p.preprintedPaper = true;
        p.printDate = false;
        p.printTitle = false;
        p.headerSpaceMm = 500; // kept within the page
        p.footerSpaceMm = 500;
        p.textColor = QStringLiteral("#1D4E89");
        const core::Practice updated = m_repo->save(p);
        QCOMPARE(updated.headerSpaceMm, core::kMaxHeaderSpaceMm);
        QCOMPARE(updated.footerSpaceMm, core::kMaxFooterSpaceMm);
        QCOMPARE(updated.textColor, QStringLiteral("#1d4e89"));
        QCOMPARE(m_repo->get(), updated);

        p.textColor = QStringLiteral("blue-ish"); // not a color: black
        QCOMPARE(m_repo->save(p).textColor, QStringLiteral("#000000"));
    }
};

QTEST_GUILESS_MAIN(TestPracticeRepository)
#include "tst_practice_repository.moc"

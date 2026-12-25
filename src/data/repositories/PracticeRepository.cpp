#include "data/repositories/PracticeRepository.h"

#include "data/repositories/RepositorySupport.h"

#include <SQLiteCpp/Database.h>
#include <SQLiteCpp/Statement.h>

namespace notamed::data {

using core::Practice;

PracticeRepository::PracticeRepository(SQLite::Database& db)
    : m_db(db)
{
}

Practice PracticeRepository::get() const
{
    return detail::guarded([&] {
        SQLite::Statement statement(m_db,
                                    "SELECT doctor_name, specialty, address, phone, "
                                    "preprinted_paper, header_space_mm, logo_file, order_number, "
                                    "print_date, print_title, footer_space_mm, text_color "
                                    "FROM practice");
        Practice p;
        if (statement.executeStep()) {
            p.doctorName = sql::toQString(statement.getColumn(0));
            p.specialty = sql::toQString(statement.getColumn(1));
            p.address = sql::toQString(statement.getColumn(2));
            p.phone = sql::toQString(statement.getColumn(3));
            p.preprintedPaper = statement.getColumn(4).getInt() != 0;
            p.headerSpaceMm = statement.getColumn(5).getInt();
            p.logoFile = sql::toQString(statement.getColumn(6));
            p.orderNumber = sql::toQString(statement.getColumn(7));
            p.printDate = statement.getColumn(8).getInt() != 0;
            p.printTitle = statement.getColumn(9).getInt() != 0;
            p.footerSpaceMm = statement.getColumn(10).getInt();
            p.textColor = sql::toQString(statement.getColumn(11));
        }
        return p;
    });
}

Practice PracticeRepository::save(const Practice& input)
{
    const Practice p = core::normalized(input);
    detail::guarded([&] {
        SQLite::Statement statement(
            m_db, "INSERT INTO practice (id, doctor_name, specialty, address, phone, "
                  "preprinted_paper, header_space_mm, logo_file, order_number, print_date, "
                  "print_title, footer_space_mm, text_color) "
                  "VALUES (1, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?) "
                  "ON CONFLICT (id) DO UPDATE SET doctor_name = excluded.doctor_name, "
                  "specialty = excluded.specialty, address = excluded.address, "
                  "phone = excluded.phone, preprinted_paper = excluded.preprinted_paper, "
                  "header_space_mm = excluded.header_space_mm, logo_file = excluded.logo_file, "
                  "order_number = excluded.order_number, print_date = excluded.print_date, "
                  "print_title = excluded.print_title, "
                  "footer_space_mm = excluded.footer_space_mm, "
                  "text_color = excluded.text_color");
        statement.bind(1, sql::toSql(p.doctorName));
        statement.bind(2, sql::toSql(p.specialty));
        statement.bind(3, sql::toSql(p.address));
        statement.bind(4, sql::toSql(p.phone));
        statement.bind(5, p.preprintedPaper ? 1 : 0);
        statement.bind(6, p.headerSpaceMm);
        statement.bind(7, sql::toSql(p.logoFile));
        statement.bind(8, sql::toSql(p.orderNumber));
        statement.bind(9, p.printDate ? 1 : 0);
        statement.bind(10, p.printTitle ? 1 : 0);
        statement.bind(11, p.footerSpaceMm);
        statement.bind(12, sql::toSql(p.textColor));
        statement.exec();
    });
    return p;
}

} // namespace notamed::data

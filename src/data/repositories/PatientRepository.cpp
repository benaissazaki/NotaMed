#include "data/repositories/PatientRepository.h"

#include "data/repositories/RepositorySupport.h"

#include <SQLiteCpp/Database.h>
#include <SQLiteCpp/Statement.h>

namespace cabinet::data {

using core::Patient;

namespace {

constexpr auto kColumns = "id, last_name, first_name, birth_date, address, phone, insertion_date, "
                          "created_at, updated_at";

Patient read(const SQLite::Statement& row)
{
    Patient p;
    p.id = sql::toUuid(row.getColumn(0));
    p.lastName = sql::toQString(row.getColumn(1));
    p.firstName = sql::toQString(row.getColumn(2));
    p.birthDate = sql::toDate(row.getColumn(3));
    p.address = sql::toQString(row.getColumn(4));
    p.phone = sql::toQString(row.getColumn(5));
    p.insertionDate = sql::toDate(row.getColumn(6));
    p.createdAt = sql::toDateTime(row.getColumn(7));
    p.updatedAt = sql::toDateTime(row.getColumn(8));
    return p;
}

Patient checked(const Patient& input, const QDate& today)
{
    Patient p = core::normalized(input);
    if (auto problems = core::validate(p, today); !problems.empty()) {
        throw InvalidPatientError(std::move(problems));
    }
    return p;
}

// Binds the editable fields to parameters 2 to 8, in table order.
void bindFields(SQLite::Statement& statement, const Patient& p)
{
    statement.bind(2, sql::toSql(p.lastName));
    statement.bind(3, sql::toSql(p.firstName));
    detail::bindOptional(statement, 4, p.birthDate);
    statement.bind(5, sql::toSql(p.address));
    statement.bind(6, sql::toSql(p.phone));
    statement.bind(7, sql::toSql(p.insertionDate));
    statement.bind(8, sql::toSql(core::searchText(p)));
}

} // namespace

PatientRepository::PatientRepository(SQLite::Database& db)
    : m_db(db)
{
}

std::vector<Patient> PatientRepository::list(const QString& search) const
{
    return detail::guarded([&] {
        const QStringList words = core::searchWords(search);
        std::string query = std::string("SELECT ") + kColumns + " FROM patient";
        for (qsizetype i = 0; i < words.size(); ++i) {
            query += i == 0 ? " WHERE " : " AND ";
            query += "instr(search_text, ?) > 0";
        }
        query += " ORDER BY search_text";

        SQLite::Statement statement(m_db, query);
        for (qsizetype i = 0; i < words.size(); ++i) {
            statement.bind(static_cast<int>(i) + 1, sql::toSql(words.at(i)));
        }
        std::vector<Patient> patients;
        while (statement.executeStep()) {
            patients.push_back(read(statement));
        }
        return patients;
    });
}

std::optional<Patient> PatientRepository::findById(const QUuid& id) const
{
    return detail::guarded([&]() -> std::optional<Patient> {
        SQLite::Statement statement(m_db, std::string("SELECT ") + kColumns +
                                              " FROM patient WHERE id = ?");
        statement.bind(1, sql::toSql(id));
        if (!statement.executeStep()) {
            return std::nullopt;
        }
        return read(statement);
    });
}

Patient PatientRepository::create(const Patient& input, const QDate& today)
{
    Patient p = checked(input, today);
    return detail::guarded([&] {
        p.id = QUuid::createUuidV7();
        p.createdAt = QDateTime::currentDateTimeUtc();
        p.updatedAt = p.createdAt;
        SQLite::Statement statement(
            m_db, "INSERT INTO patient (id, last_name, first_name, birth_date, address, phone, "
                  "insertion_date, search_text, created_at, updated_at) "
                  "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)");
        statement.bind(1, sql::toSql(p.id));
        bindFields(statement, p);
        statement.bind(9, sql::toSql(p.createdAt));
        statement.bind(10, sql::toSql(p.updatedAt));
        statement.exec();
        return *findById(p.id);
    });
}

Patient PatientRepository::update(const Patient& input, const QDate& today)
{
    Patient p = checked(input, today);
    return detail::guarded([&] {
        SQLite::Statement statement(
            m_db, "UPDATE patient SET last_name = ?2, first_name = ?3, birth_date = ?4, "
                  "address = ?5, phone = ?6, insertion_date = ?7, search_text = ?8, "
                  "updated_at = ?9 WHERE id = ?1");
        statement.bind(1, sql::toSql(p.id));
        bindFields(statement, p);
        statement.bind(9, sql::toSql(QDateTime::currentDateTimeUtc()));
        if (statement.exec() == 0) {
            throw NotFoundError("No such patient");
        }
        return *findById(p.id);
    });
}

void PatientRepository::remove(const QUuid& id)
{
    detail::guarded([&] {
        SQLite::Statement statement(m_db, "DELETE FROM patient WHERE id = ?");
        statement.bind(1, sql::toSql(id));
        if (statement.exec() == 0) {
            throw NotFoundError("No such patient");
        }
    });
}

} // namespace cabinet::data

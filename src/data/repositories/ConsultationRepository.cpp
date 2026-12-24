#include "data/repositories/ConsultationRepository.h"

#include "data/repositories/MedicationRepository.h"
#include "data/repositories/RepositorySupport.h"

#include <SQLiteCpp/Database.h>
#include <SQLiteCpp/Statement.h>
#include <unordered_map>

namespace notamed::data {

using core::Consultation;
using core::ConsultationLine;

namespace {

constexpr auto kColumns = "id, patient_id, date, symptoms, diseases, created_at, updated_at";

Consultation read(const SQLite::Statement& row)
{
    Consultation c;
    c.id = sql::toUuid(row.getColumn(0));
    c.patientId = sql::toUuid(row.getColumn(1));
    c.date = sql::toDate(row.getColumn(2));
    c.symptoms = sql::toQString(row.getColumn(3));
    c.diseases = sql::toQString(row.getColumn(4));
    c.createdAt = sql::toDateTime(row.getColumn(5));
    c.updatedAt = sql::toDateTime(row.getColumn(6));
    return c;
}

Consultation checked(const Consultation& input, const QDate& today)
{
    Consultation c = core::normalized(input);
    if (auto problems = core::validate(c, today); !problems.empty()) {
        throw InvalidConsultationError(std::move(problems));
    }
    return c;
}

} // namespace

ConsultationRepository::ConsultationRepository(SQLite::Database& db)
    : m_db(db)
{
}

std::vector<Consultation> ConsultationRepository::listForPatient(const QUuid& patientId) const
{
    return detail::guarded([&] {
        SQLite::Statement statement(m_db, std::string("SELECT ") + kColumns +
                                              " FROM consultation WHERE patient_id = ?"
                                              " ORDER BY date DESC, created_at DESC");
        statement.bind(1, sql::toSql(patientId));
        std::vector<Consultation> consultations;
        while (statement.executeStep()) {
            consultations.push_back(read(statement));
        }
        readLines(consultations, "c.patient_id = ?", patientId);
        return consultations;
    });
}

std::optional<Consultation> ConsultationRepository::findById(const QUuid& id) const
{
    return detail::guarded([&]() -> std::optional<Consultation> {
        SQLite::Statement statement(m_db, std::string("SELECT ") + kColumns +
                                              " FROM consultation WHERE id = ?");
        statement.bind(1, sql::toSql(id));
        if (!statement.executeStep()) {
            return std::nullopt;
        }
        std::vector<Consultation> found{read(statement)};
        readLines(found, "c.id = ?", id);
        return found.front();
    });
}

std::vector<RecentConsultation> ConsultationRepository::recent(int limit) const
{
    return detail::guarded([&] {
        SQLite::Statement statement(m_db, "SELECT p.id, p.last_name, p.first_name, c.date, "
                                          "c.symptoms, c.diseases FROM consultation c "
                                          "JOIN patient p ON p.id = c.patient_id "
                                          "ORDER BY c.date DESC, c.created_at DESC LIMIT ?");
        statement.bind(1, limit);
        std::vector<RecentConsultation> consultations;
        while (statement.executeStep()) {
            consultations.push_back({.patientId = sql::toUuid(statement.getColumn(0)),
                                     .lastName = sql::toQString(statement.getColumn(1)),
                                     .firstName = sql::toQString(statement.getColumn(2)),
                                     .date = sql::toDate(statement.getColumn(3)),
                                     .symptoms = sql::toQString(statement.getColumn(4)),
                                     .diseases = sql::toQString(statement.getColumn(5))});
        }
        return consultations;
    });
}

Consultation ConsultationRepository::create(const Consultation& input, const QDate& today)
{
    Consultation c = checked(input, today);
    return detail::guarded([&] {
        detail::Savepoint transaction(m_db);
        c.id = QUuid::createUuidV7();
        c.createdAt = QDateTime::currentDateTimeUtc();
        SQLite::Statement statement(m_db,
                                    "INSERT INTO consultation (id, patient_id, date, symptoms, "
                                    "diseases, created_at, updated_at) "
                                    "VALUES (?, ?, ?, ?, ?, ?, ?)");
        statement.bind(1, sql::toSql(c.id));
        statement.bind(2, sql::toSql(c.patientId));
        statement.bind(3, sql::toSql(c.date));
        statement.bind(4, sql::toSql(c.symptoms));
        statement.bind(5, sql::toSql(c.diseases));
        statement.bind(6, sql::toSql(c.createdAt));
        statement.bind(7, sql::toSql(c.createdAt));
        statement.exec();
        writeLines(c);
        transaction.commit();
        return *findById(c.id);
    });
}

Consultation ConsultationRepository::update(const Consultation& input, const QDate& today)
{
    const Consultation c = checked(input, today);
    return detail::guarded([&] {
        detail::Savepoint transaction(m_db);
        SQLite::Statement statement(m_db, "UPDATE consultation SET date = ?, symptoms = ?, "
                                          "diseases = ?, updated_at = ? WHERE id = ?");
        statement.bind(1, sql::toSql(c.date));
        statement.bind(2, sql::toSql(c.symptoms));
        statement.bind(3, sql::toSql(c.diseases));
        statement.bind(4, sql::toSql(QDateTime::currentDateTimeUtc()));
        statement.bind(5, sql::toSql(c.id));
        if (statement.exec() == 0) {
            throw NotFoundError("No such consultation");
        }
        writeLines(c);
        transaction.commit();
        return *findById(c.id);
    });
}

void ConsultationRepository::remove(const QUuid& id)
{
    detail::guarded([&] {
        SQLite::Statement statement(m_db, "DELETE FROM consultation WHERE id = ?");
        statement.bind(1, sql::toSql(id));
        if (statement.exec() == 0) {
            throw NotFoundError("No such consultation");
        }
    });
}

void ConsultationRepository::writeLines(const Consultation& consultation)
{
    SQLite::Statement clear(m_db, "DELETE FROM consultation_medication WHERE consultation_id = ?");
    clear.bind(1, sql::toSql(consultation.id));
    clear.exec();

    MedicationRepository medications(m_db);
    SQLite::Statement insert(m_db,
                             "INSERT INTO consultation_medication (consultation_id, position, "
                             "medication_id, quantity, duration) VALUES (?, ?, ?, ?, ?)");
    int position = 0;
    for (const ConsultationLine& line : consultation.lines) {
        const core::Medication medication = medications.findOrCreate(line.medicationName);
        insert.bind(1, sql::toSql(consultation.id));
        insert.bind(2, position++);
        insert.bind(3, sql::toSql(medication.id));
        insert.bind(4, sql::toSql(line.quantity));
        insert.bind(5, sql::toSql(line.duration));
        insert.exec();
        insert.reset();
    }
}

void ConsultationRepository::readLines(std::vector<Consultation>& consultations, const char* where,
                                       const QUuid& id) const
{
    std::unordered_map<QString, Consultation*> byId;
    for (Consultation& c : consultations) {
        byId.emplace(c.id.toString(QUuid::WithoutBraces), &c);
    }
    SQLite::Statement statement(
        m_db, std::string("SELECT l.consultation_id, l.medication_id, m.name, l.quantity, "
                          "l.duration "
                          "FROM consultation_medication l "
                          "JOIN consultation c ON c.id = l.consultation_id "
                          "JOIN medication m ON m.id = l.medication_id WHERE ") +
                  where + " ORDER BY l.consultation_id, l.position");
    statement.bind(1, sql::toSql(id));
    while (statement.executeStep()) {
        const auto found = byId.find(sql::toQString(statement.getColumn(0)));
        if (found != byId.end()) {
            found->second->lines.push_back(
                {.medicationId = sql::toUuid(statement.getColumn(1)),
                 .medicationName = sql::toQString(statement.getColumn(2)),
                 .quantity = sql::toQString(statement.getColumn(3)),
                 .duration = sql::toQString(statement.getColumn(4))});
        }
    }
}

} // namespace notamed::data

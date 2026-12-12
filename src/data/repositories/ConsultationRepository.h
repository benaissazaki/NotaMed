#pragma once

#include "core/domain/Consultation.h"
#include "data/DataError.h"

#include <QDate>
#include <QString>
#include <QUuid>

#include <optional>
#include <vector>

namespace SQLite {
class Database;
}

namespace cabinet::data {

using InvalidConsultationError = ValidationError<core::ConsultationProblem>;

// A consultation with its patient's name, for the home page.
struct RecentConsultation
{
    QUuid patientId;
    QString lastName;
    QString firstName;
    QDate date;
    QString symptoms;
    QString diseases;
};

// Stores consultations with their medications. Errors are DataError
// (InvalidConsultationError when validation fails, NotFoundError for an unknown id).
class ConsultationRepository
{
public:
    explicit ConsultationRepository(SQLite::Database& db);

    // The patient's consultations with their medications, newest first.
    [[nodiscard]] std::vector<core::Consultation> listForPatient(const QUuid& patientId) const;
    [[nodiscard]] std::optional<core::Consultation> findById(const QUuid& id) const;
    // The `limit` latest consultations of all patients, newest first.
    [[nodiscard]] std::vector<RecentConsultation> recent(int limit) const;

    // Each returns the consultation as stored. A line's medication is found by its name
    // (ignoring case and accents) or added to the medications, in the same transaction.
    // `today` decides which dates are in the future.
    core::Consultation create(const core::Consultation& input,
                              const QDate& today = QDate::currentDate());
    core::Consultation update(const core::Consultation& input,
                              const QDate& today = QDate::currentDate());
    void remove(const QUuid& id);

private:
    // Replaces the consultation's lines, finding or adding their medications.
    void writeLines(const core::Consultation& consultation);
    // Reads the lines of the consultations selected by `where` (bound to `id`) into them.
    void readLines(std::vector<core::Consultation>& consultations, const char* where,
                   const QUuid& id) const;

    SQLite::Database& m_db;
};

} // namespace cabinet::data

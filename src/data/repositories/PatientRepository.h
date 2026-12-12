#pragma once

#include "core/domain/Patient.h"
#include "data/DataError.h"

#include <QDate>
#include <QString>
#include <QUuid>

#include <optional>
#include <vector>

namespace SQLite {
class Database;
}

namespace notamed::data {

using InvalidPatientError = ValidationError<core::PatientProblem>;

// Stores patients. Errors are DataError (InvalidPatientError when validation fails,
// NotFoundError for an unknown id).
class PatientRepository
{
public:
    explicit PatientRepository(SQLite::Database& db);

    // Patients matching every word of `search` (name, birth date, phone; accents and case
    // ignored), sorted by last name then first name. An empty search lists everyone.
    [[nodiscard]] std::vector<core::Patient> list(const QString& search = {}) const;
    [[nodiscard]] std::optional<core::Patient> findById(const QUuid& id) const;

    // Each returns the patient as stored. `today` decides which dates are in the future.
    core::Patient create(const core::Patient& input, const QDate& today = QDate::currentDate());
    core::Patient update(const core::Patient& input, const QDate& today = QDate::currentDate());
    void remove(const QUuid& id);

private:
    SQLite::Database& m_db;
};

} // namespace notamed::data

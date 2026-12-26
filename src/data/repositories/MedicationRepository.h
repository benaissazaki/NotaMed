#pragma once

#include "core/domain/Medication.h"
#include "data/DataError.h"

#include <QString>
#include <QUuid>

#include <optional>
#include <vector>

namespace SQLite {
class Database;
}

namespace notamed::data {

using InvalidMedicationError = ValidationError<core::MedicationProblem>;

// The medications of the official list (migration 0007) in the database. One that the doctor has
// renamed is theirs: not counted.
struct OfficialMedications
{
    int unused = 0;     // never given at a consultation
    int prescribed = 0; // the others: consultations need them
    // Whether the list was taken out: most of it is missing, not just a few deleted by hand.
    bool removed = false;
};

// Stores medications. Errors are DataError (InvalidMedicationError when validation fails
// or the name is taken, NotFoundError for an unknown id).
class MedicationRepository
{
public:
    explicit MedicationRepository(SQLite::Database& db);

    // Medications whose name holds every word of `search` (accents and case ignored), sorted
    // by name, those that start with its first word before the others. "5mg" also finds
    // "5 mg". An empty search lists them all.
    [[nodiscard]] std::vector<core::Medication> list(const QString& search = {}) const;
    [[nodiscard]] std::optional<core::Medication> findById(const QUuid& id) const;
    // The medication with this name, ignoring case, accents and extra spaces.
    [[nodiscard]] std::optional<core::Medication> findByName(const QString& name) const;
    // The medication with this name, added to the list if it is not there yet.
    core::Medication findOrCreate(const QString& name);

    // Each returns the medication as stored.
    core::Medication create(const core::Medication& input);
    core::Medication update(const core::Medication& input);
    // Refused (InUse) once a consultation gives the medication.
    void remove(const QUuid& id);

    [[nodiscard]] OfficialMedications official() const;
    // Removes the unused ones. Returns how many.
    int removeOfficial();
    // Adds those that are missing, except the names already in the list. Returns how many.
    int restoreOfficial();

private:
    // Normalizes and validates `input`, including that no other medication has its name.
    [[nodiscard]] core::Medication checked(const core::Medication& input) const;

    SQLite::Database& m_db;
};

} // namespace notamed::data

#pragma once

#include <QDateTime>
#include <QString>
#include <QUuid>

#include <vector>

namespace notamed::core {

struct Medication
{
    QUuid id; // managed by the data layer
    QString name;
    QDateTime createdAt; // managed by the data layer
    QDateTime updatedAt;

    bool operator==(const Medication&) const = default;
};

enum class MedicationProblem
{
    MissingName,
    DuplicateName, // found by the data layer: another medication has the same search text
    InUse,         // found by the data layer: consultations give it, so it cannot be deleted
};

// Trims the name and collapses runs of spaces.
[[nodiscard]] Medication normalized(Medication medication);

// Empty when the medication can be stored (uniqueness is checked when storing).
[[nodiscard]] std::vector<MedicationProblem> validate(const Medication& medication);

// The name in search form. Two medications may not share it, so "Doliprane" and
// "doliprane" are the same medication.
[[nodiscard]] QString searchText(const Medication& medication);

} // namespace notamed::core

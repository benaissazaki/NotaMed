#include "core/domain/Medication.h"

#include "core/text/SearchNormalizer.h"

namespace cabinet::core {

Medication normalized(Medication medication)
{
    medication.name = medication.name.simplified();
    return medication;
}

std::vector<MedicationProblem> validate(const Medication& medication)
{
    std::vector<MedicationProblem> problems;
    if (medication.name.isEmpty()) {
        problems.push_back(MedicationProblem::MissingName);
    }
    return problems;
}

QString searchText(const Medication& medication)
{
    return normalizeForSearch(medication.name);
}

} // namespace cabinet::core

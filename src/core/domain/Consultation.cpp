#include "core/domain/Consultation.h"

#include <algorithm>

namespace notamed::core {

Consultation normalized(Consultation consultation)
{
    consultation.symptoms = consultation.symptoms.trimmed();
    consultation.diseases = consultation.diseases.trimmed();
    for (ConsultationLine& line : consultation.lines) {
        line.medicationName = line.medicationName.simplified();
        line.quantity = line.quantity.simplified();
        line.duration = line.duration.simplified();
    }
    std::erase_if(consultation.lines, [](const ConsultationLine& line) {
        return line.medicationName.isEmpty() && line.quantity.isEmpty() && line.duration.isEmpty();
    });
    return consultation;
}

std::vector<ConsultationProblem> validate(const Consultation& consultation, const QDate& today)
{
    std::vector<ConsultationProblem> problems;
    if (!consultation.date.isValid()) {
        problems.push_back(ConsultationProblem::MissingDate);
    } else if (consultation.date > today) {
        problems.push_back(ConsultationProblem::DateInFuture);
    }
    if (std::ranges::any_of(consultation.lines, [](const ConsultationLine& line) {
            return line.medicationName.isEmpty();
        })) {
        problems.push_back(ConsultationProblem::LineWithoutMedication);
    }
    return problems;
}

} // namespace notamed::core

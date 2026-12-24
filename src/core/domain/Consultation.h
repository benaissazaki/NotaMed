#pragma once

#include <QDate>
#include <QDateTime>
#include <QString>
#include <QUuid>

#include <vector>

namespace notamed::core {

// A medication given at a consultation. The data layer finds the medication by its name
// (ignoring case and accents), or adds it to the list.
struct ConsultationLine
{
    QUuid medicationId; // managed by the data layer
    QString medicationName;
    QString quantity; // free text: "2 comprimés", "1 sachet matin et soir"
    QString duration; // free text: "5 jours", "1 mois"

    bool operator==(const ConsultationLine&) const = default;
};

struct Consultation
{
    QUuid id; // managed by the data layer
    QUuid patientId;
    QDate date;
    QString symptoms; // free text
    QString diseases; // free text
    std::vector<ConsultationLine> lines;
    QDateTime createdAt; // managed by the data layer
    QDateTime updatedAt;

    bool operator==(const Consultation&) const = default;
};

enum class ConsultationProblem
{
    MissingDate,
    DateInFuture,
    LineWithoutMedication, // a quantity or duration with no medication name
};

// Trims the texts, collapses spaces in names and quantities, and drops empty lines.
[[nodiscard]] Consultation normalized(Consultation consultation);

// Empty when the consultation can be stored. `today` decides which dates are in the future.
[[nodiscard]] std::vector<ConsultationProblem> validate(const Consultation& consultation,
                                                        const QDate& today);

} // namespace notamed::core

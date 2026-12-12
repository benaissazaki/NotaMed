#pragma once

#include <QDate>
#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QUuid>

#include <vector>

namespace notamed::core {

struct Patient
{
    QUuid id; // managed by the data layer
    QString lastName;
    QString firstName;
    QDate birthDate; // invalid: unknown
    QString address; // free text, may span several lines
    QString phone;
    QDate insertionDate; // when the patient joined the practice
    QDateTime createdAt; // managed by the data layer
    QDateTime updatedAt;

    bool operator==(const Patient&) const = default;
};

enum class PatientProblem
{
    MissingLastName,
    MissingFirstName,
    BirthDateInFuture,
    BirthDateTooOld,
    MissingInsertionDate,
    InsertionDateInFuture,
    InvalidPhone,
};

// Trims every field and collapses runs of spaces in names and the phone number.
[[nodiscard]] Patient normalized(Patient patient);

// Empty when the patient can be stored. `today` decides which dates are in the future.
[[nodiscard]] std::vector<PatientProblem> validate(const Patient& patient, const QDate& today);

// What a search matches: the name, the birth date as typed (DD/MM/YYYY) and the phone
// number's digits, in search form (see normalizeForSearch). Names come first, so sorting
// by it sorts by last name, then first name.
[[nodiscard]] QString searchText(const Patient& patient);

// The words of a patient search, in search form. A phone number typed with separators
// ("05.55.12.34.56", "05-55") becomes its digits, as searchText() stores them.
[[nodiscard]] QStringList searchWords(QStringView search);

// Full years between `birthDate` and `today`; -1 when the birth date is unknown.
[[nodiscard]] int ageOn(const QDate& birthDate, const QDate& today);

} // namespace notamed::core

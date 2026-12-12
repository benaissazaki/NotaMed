#include "core/domain/Patient.h"

#include "core/text/SearchNormalizer.h"

#include <algorithm>

namespace notamed::core {

namespace {

// Earliest birth date accepted: catches typos such as 1095 for 1995.
const QDate kEarliestBirthDate(1900, 1, 1);

QString digitsOf(const QString& text)
{
    QString digits;
    for (const QChar c : text) {
        if (c.isDigit()) {
            digits += c;
        }
    }
    return digits;
}

// Digits with the usual separators: spaces, dots, dashes, parentheses, a leading +.
bool isPhoneNumber(const QString& phone)
{
    for (qsizetype i = 0; i < phone.size(); ++i) {
        const QChar c = phone.at(i);
        const bool allowed = c.isDigit() || c == u' ' || c == u'.' || c == u'-' || c == u'(' ||
                             c == u')' || (c == u'+' && i == 0);
        if (!allowed) {
            return false;
        }
    }
    return digitsOf(phone).size() >= 6;
}

} // namespace

Patient normalized(Patient patient)
{
    patient.lastName = patient.lastName.simplified();
    patient.firstName = patient.firstName.simplified();
    patient.address = patient.address.trimmed();
    patient.phone = patient.phone.simplified();
    return patient;
}

std::vector<PatientProblem> validate(const Patient& patient, const QDate& today)
{
    std::vector<PatientProblem> problems;
    if (patient.lastName.isEmpty()) {
        problems.push_back(PatientProblem::MissingLastName);
    }
    if (patient.firstName.isEmpty()) {
        problems.push_back(PatientProblem::MissingFirstName);
    }
    if (patient.birthDate.isValid()) {
        if (patient.birthDate > today) {
            problems.push_back(PatientProblem::BirthDateInFuture);
        } else if (patient.birthDate < kEarliestBirthDate) {
            problems.push_back(PatientProblem::BirthDateTooOld);
        }
    }
    if (!patient.insertionDate.isValid()) {
        problems.push_back(PatientProblem::MissingInsertionDate);
    } else if (patient.insertionDate > today) {
        problems.push_back(PatientProblem::InsertionDateInFuture);
    }
    if (!patient.phone.isEmpty() && !isPhoneNumber(patient.phone)) {
        problems.push_back(PatientProblem::InvalidPhone);
    }
    return problems;
}

QString searchText(const Patient& patient)
{
    QString text = patient.lastName + u' ' + patient.firstName;
    if (patient.birthDate.isValid()) {
        text += u' ' + patient.birthDate.toString(u"dd/MM/yyyy");
    }
    if (!patient.phone.isEmpty()) {
        text += u' ' + digitsOf(patient.phone);
    }
    return normalizeForSearch(text);
}

QStringList searchWords(QStringView search)
{
    QStringList words = normalizeForSearch(search).split(u' ', Qt::SkipEmptyParts);
    for (QString& word : words) {
        const bool phoneLike = std::ranges::all_of(word, [](QChar c) {
            return c.isDigit() || c == u'.' || c == u'-' || c == u'(' || c == u')' || c == u'+';
        });
        if (phoneLike && std::ranges::any_of(word, [](QChar c) { return c.isDigit(); })) {
            word = digitsOf(word);
        }
    }
    return words;
}

int ageOn(const QDate& birthDate, const QDate& today)
{
    if (!birthDate.isValid() || birthDate > today) {
        return -1;
    }
    int age = today.year() - birthDate.year();
    if (today.month() < birthDate.month() ||
        (today.month() == birthDate.month() && today.day() < birthDate.day())) {
        --age;
    }
    return age;
}

} // namespace notamed::core

#include "PatientFormController.h"

#include "AppServices.h"
#include "FormDates.h"

#include <QDate>

namespace notamed::app {

using core::Patient;
using core::PatientProblem;

namespace {

// The field a problem is about, and its message.
std::pair<QString, QString> describe(PatientProblem problem)
{
    switch (problem) {
    case PatientProblem::MissingLastName:
        return {QStringLiteral("lastName"), PatientFormController::tr("Enter the last name.")};
    case PatientProblem::MissingFirstName:
        return {QStringLiteral("firstName"), PatientFormController::tr("Enter the first name.")};
    case PatientProblem::BirthDateInFuture:
        return {QStringLiteral("birthDate"),
                PatientFormController::tr("This date is in the future.")};
    case PatientProblem::BirthDateTooOld:
        return {QStringLiteral("birthDate"), PatientFormController::tr("Check the year of birth.")};
    case PatientProblem::MissingInsertionDate:
        return {QStringLiteral("insertionDate"), PatientFormController::tr("Enter the date.")};
    case PatientProblem::InsertionDateInFuture:
        return {QStringLiteral("insertionDate"),
                PatientFormController::tr("This date is in the future.")};
    case PatientProblem::InvalidPhone:
        return {QStringLiteral("phone"),
                PatientFormController::tr(
                    "Digits only, at least 6. Spaces, dots and dashes are allowed.")};
    }
    return {QStringLiteral("form"), {}};
}

} // namespace

PatientFormController::PatientFormController(QObject* parent)
    : QObject(parent)
{
    startNew();
}

int PatientFormController::age() const
{
    return core::ageOn(parseFormDate(m_birthDate), QDate::currentDate());
}

QString PatientFormController::patientId() const
{
    return m_id.isNull() ? QString() : m_id.toString(QUuid::WithoutBraces);
}

bool PatientFormController::modified() const
{
    // Compares the text as typed, so a half-typed date counts as a change.
    return m_lastName != m_original.lastName || m_firstName != m_original.firstName ||
           m_birthDate != formDate(m_original.birthDate) ||
           m_address.trimmed() != m_original.address || // as it would be stored
           m_phone != m_original.phone || m_insertionDate != formDate(m_original.insertionDate);
}

void PatientFormController::startNew()
{
    Patient patient;
    patient.insertionDate = QDate::currentDate();
    show(patient);
}

void PatientFormController::load(const QString& id)
{
    std::optional<Patient> patient;
    try {
        patient = AppServices::instance()->patients().findById(QUuid::fromString(id));
    } catch (const data::DataError& e) {
        qWarning("Cannot load patient: %s", e.what());
    }
    if (patient) {
        show(*patient);
    } else {
        startNew();
    }
}

void PatientFormController::discard()
{
    show(m_original);
}

bool PatientFormController::save()
{
    // Dates first: a date typed in part never reaches the repository.
    QVariantMap errors;
    const QString incomplete = tr("Incomplete date: day, month and year (DD/MM/YYYY).");
    if (!m_birthDate.isEmpty() && !parseFormDate(m_birthDate).isValid()) {
        errors.insert(QStringLiteral("birthDate"), incomplete);
    }
    if (!m_insertionDate.isEmpty() && !parseFormDate(m_insertionDate).isValid()) {
        errors.insert(QStringLiteral("insertionDate"), incomplete);
    }
    if (!errors.isEmpty()) {
        setErrors(errors);
        return false;
    }

    try {
        auto& repository = AppServices::instance()->patients();
        const Patient stored =
            isNew() ? repository.create(current()) : repository.update(current());
        showSaved(stored);
        AppServices::instance()->notifyPatientsChanged();
        emit saved(patientId());
        return true;
    } catch (const data::InvalidPatientError& e) {
        for (const PatientProblem problem : e.problems()) {
            const auto [field, message] = describe(problem);
            errors.insert(field, message);
        }
    } catch (const data::DataError& e) {
        qWarning("Cannot save patient: %s", e.what());
        errors.insert(QStringLiteral("form"), tr("The patient could not be saved."));
    }
    setErrors(errors);
    return false;
}

bool PatientFormController::remove()
{
    if (isNew()) {
        return false;
    }
    try {
        AppServices::instance()->patients().remove(m_id);
    } catch (const data::DataError& e) {
        qWarning("Cannot delete patient: %s", e.what());
        setErrors({{QStringLiteral("form"), tr("The patient could not be deleted.")}});
        return false;
    }
    AppServices::instance()->notifyPatientsChanged();
    AppServices::instance()->notifyConsultationsChanged(); // theirs went with them
    emit removed();
    startNew();
    return true;
}

void PatientFormController::clearError(const QString& field)
{
    if (m_errors.contains(field) || m_errors.contains(QStringLiteral("form"))) {
        m_errors.remove(field);
        m_errors.remove(QStringLiteral("form"));
        emit errorsChanged();
    }
}

void PatientFormController::show(const Patient& patient)
{
    m_address = patient.address;
    showSaved(patient);
}

void PatientFormController::showSaved(const Patient& patient)
{
    m_original = patient;
    m_id = patient.id;
    m_lastName = patient.lastName;
    m_firstName = patient.firstName;
    m_birthDate = formDate(patient.birthDate);
    m_phone = patient.phone;
    m_insertionDate = formDate(patient.insertionDate);
    setErrors({});
    emit loaded();
    emit changed();
}

void PatientFormController::setErrors(const QVariantMap& errors)
{
    if (errors != m_errors) {
        m_errors = errors;
        emit errorsChanged();
    }
}

Patient PatientFormController::current() const
{
    Patient p = m_original; // keeps the id and timestamps
    p.lastName = m_lastName;
    p.firstName = m_firstName;
    p.birthDate = parseFormDate(m_birthDate);
    p.address = m_address;
    p.phone = m_phone;
    p.insertionDate = parseFormDate(m_insertionDate);
    return p;
}

} // namespace notamed::app

#include "MedicationFormController.h"

#include "AppServices.h"

namespace notamed::app {

using core::Medication;
using core::MedicationProblem;

MedicationFormController::MedicationFormController(QObject* parent)
    : QObject(parent)
{
    startNew();
}

QString MedicationFormController::medicationId() const
{
    return isNew() ? QString() : m_original.id.toString(QUuid::WithoutBraces);
}

void MedicationFormController::startNew()
{
    show({});
}

void MedicationFormController::load(const QString& id)
{
    std::optional<Medication> medication;
    try {
        medication = AppServices::instance()->medications().findById(QUuid::fromString(id));
    } catch (const data::DataError& e) {
        qWarning("Cannot load medication: %s", e.what());
    }
    show(medication.value_or(Medication{}));
}

bool MedicationFormController::save()
{
    Medication medication = m_original; // keeps the id and timestamps
    medication.name = m_name;
    QVariantMap errors;
    try {
        auto& repository = AppServices::instance()->medications();
        const Medication stored =
            isNew() ? repository.create(medication) : repository.update(medication);
        show(stored);
        AppServices::instance()->notifyMedicationsChanged();
        emit saved(medicationId());
        return true;
    } catch (const data::InvalidMedicationError& e) {
        for (const MedicationProblem problem : e.problems()) {
            switch (problem) {
            case MedicationProblem::MissingName:
                errors.insert(QStringLiteral("name"), tr("Enter the name of the medication."));
                break;
            case MedicationProblem::DuplicateName:
                errors.insert(QStringLiteral("name"),
                              tr("This medication is already in the list."));
                break;
            case MedicationProblem::InUse: // only when deleting
                break;
            }
        }
    } catch (const data::DataError& e) {
        qWarning("Cannot save medication: %s", e.what());
        errors.insert(QStringLiteral("form"), tr("The medication could not be saved."));
    }
    setErrors(errors);
    return false;
}

bool MedicationFormController::remove()
{
    if (isNew()) {
        return false;
    }
    try {
        AppServices::instance()->medications().remove(m_original.id);
    } catch (const data::InvalidMedicationError&) {
        setErrors({{QStringLiteral("form"),
                    tr("This medication was given at consultations, so it cannot be deleted. "
                       "You can still rename it.")}});
        return false;
    } catch (const data::DataError& e) {
        qWarning("Cannot delete medication: %s", e.what());
        setErrors({{QStringLiteral("form"), tr("The medication could not be deleted.")}});
        return false;
    }
    AppServices::instance()->notifyMedicationsChanged();
    emit removed();
    startNew();
    return true;
}

void MedicationFormController::clearError(const QString& field)
{
    if (m_errors.contains(field) || m_errors.contains(QStringLiteral("form"))) {
        m_errors.remove(field);
        m_errors.remove(QStringLiteral("form"));
        emit errorsChanged();
    }
}

void MedicationFormController::show(const Medication& medication)
{
    m_original = medication;
    m_name = medication.name;
    setErrors({});
    emit loaded();
    emit changed();
}

void MedicationFormController::setErrors(const QVariantMap& errors)
{
    if (errors != m_errors) {
        m_errors = errors;
        emit errorsChanged();
    }
}

} // namespace notamed::app

#include "ConsultationFormController.h"

#include "AppServices.h"
#include "FormDates.h"

#include <QDate>

#include <algorithm>

namespace notamed::app {

using core::Consultation;
using core::ConsultationLine;
using core::ConsultationProblem;

namespace {

// Lines compared by what was typed, not by the medications' ids.
bool sameLines(const std::vector<ConsultationLine>& a, const std::vector<ConsultationLine>& b)
{
    return std::ranges::equal(a, b, [](const ConsultationLine& x, const ConsultationLine& y) {
        return x.medicationName == y.medicationName && x.quantity == y.quantity &&
               x.duration == y.duration;
    });
}

} // namespace

ConsultationFormController::ConsultationFormController(QObject* parent)
    : QObject(parent)
{
    show({});
}

QString ConsultationFormController::consultationId() const
{
    return isNew() ? QString() : m_original.id.toString(QUuid::WithoutBraces);
}

QString ConsultationFormController::patientId() const
{
    return m_original.patientId.isNull() ? QString()
                                         : m_original.patientId.toString(QUuid::WithoutBraces);
}

bool ConsultationFormController::modified() const
{
    // Compared as it would be stored: empty lines and extra spaces are not changes. A
    // half-typed date is.
    const Consultation now = core::normalized(current());
    return m_date != formDate(m_original.date) || now.symptoms != m_original.symptoms ||
           now.diseases != m_original.diseases || !sameLines(now.lines, m_original.lines);
}

bool ConsultationFormController::hasMedications() const
{
    return std::ranges::any_of(m_lines.lines(), [](const ConsultationLine& line) {
        return !line.medicationName.trimmed().isEmpty();
    });
}

QString ConsultationFormController::renewableDate() const
{
    return isNew() ? formDate(m_renewableDate) : QString();
}

void ConsultationFormController::startNew(const QString& patientId)
{
    Consultation consultation;
    consultation.patientId = QUuid::fromString(patientId);
    consultation.date = QDate::currentDate();
    m_renewable.clear();
    m_renewableDate = {};
    try {
        // Newest first.
        for (const Consultation& earlier :
             AppServices::instance()->consultations().listForPatient(consultation.patientId)) {
            if (!earlier.lines.empty()) {
                m_renewable = earlier.lines;
                m_renewableDate = earlier.date;
                break;
            }
        }
    } catch (const data::DataError& e) {
        qWarning("Cannot read the earlier consultations: %s", e.what());
    }
    show(consultation);
    m_lines.append(); // ready for the first medication
}

bool ConsultationFormController::load(const QString& id)
{
    std::optional<Consultation> consultation;
    try {
        consultation = AppServices::instance()->consultations().findById(QUuid::fromString(id));
    } catch (const data::DataError& e) {
        qWarning("Cannot load consultation: %s", e.what());
    }
    show(consultation.value_or(Consultation{}));
    return consultation.has_value();
}

void ConsultationFormController::discard()
{
    const bool wasNew = isNew();
    show(m_original);
    if (wasNew) {
        m_lines.append();
    }
}

bool ConsultationFormController::save()
{
    m_lines.clearErrors();
    QVariantMap errors;
    if (!m_date.isEmpty() && !parseFormDate(m_date).isValid()) {
        setErrors(
            {{QStringLiteral("date"), tr("Incomplete date: day, month and year (DD/MM/YYYY).")}});
        return false;
    }

    try {
        const bool addsMedications = m_lines.hasNewMedications();
        auto& repository = AppServices::instance()->consultations();
        const Consultation stored =
            isNew() ? repository.create(current()) : repository.update(current());
        showSaved(stored);
        AppServices::instance()->notifyConsultationsChanged();
        if (addsMedications) {
            AppServices::instance()->notifyMedicationsChanged();
        }
        emit saved(consultationId());
        return true;
    } catch (const data::InvalidConsultationError& e) {
        for (const ConsultationProblem problem : e.problems()) {
            switch (problem) {
            case ConsultationProblem::MissingDate:
                errors.insert(QStringLiteral("date"), tr("Enter the date."));
                break;
            case ConsultationProblem::DateInFuture:
                errors.insert(QStringLiteral("date"), tr("This date is in the future."));
                break;
            case ConsultationProblem::LineWithoutMedication: {
                int row = 0;
                for (const ConsultationLine& line : m_lines.lines()) {
                    if (line.medicationName.trimmed().isEmpty() &&
                        (!line.quantity.trimmed().isEmpty() ||
                         !line.duration.trimmed().isEmpty())) {
                        m_lines.setError(row, tr("Enter the medication, or clear the line."));
                    }
                    ++row;
                }
                errors.insert(QStringLiteral("lines"), tr("A medication is missing."));
                break;
            }
            }
        }
    } catch (const data::DataError& e) {
        qWarning("Cannot save consultation: %s", e.what());
        errors.insert(QStringLiteral("form"), tr("The consultation could not be saved."));
    }
    setErrors(errors);
    return false;
}

bool ConsultationFormController::remove()
{
    if (isNew()) {
        return false;
    }
    try {
        AppServices::instance()->consultations().remove(m_original.id);
    } catch (const data::DataError& e) {
        qWarning("Cannot delete consultation: %s", e.what());
        setErrors({{QStringLiteral("form"), tr("The consultation could not be deleted.")}});
        return false;
    }
    AppServices::instance()->notifyConsultationsChanged();
    emit removed();
    show({});
    return true;
}

void ConsultationFormController::clearError(const QString& field)
{
    if (m_errors.contains(field) || m_errors.contains(QStringLiteral("form"))) {
        m_errors.remove(field);
        m_errors.remove(QStringLiteral("form"));
        emit errorsChanged();
    }
}

void ConsultationFormController::renew()
{
    m_lines.setLines(m_renewable);
    clearError(QStringLiteral("lines"));
    emit changed();
}

void ConsultationFormController::addLine()
{
    m_lines.append();
    emit changed();
}

void ConsultationFormController::removeLine(int row)
{
    m_lines.remove(row);
    clearError(QStringLiteral("lines"));
    emit changed();
}

void ConsultationFormController::setMedicationName(int row, const QString& name)
{
    m_lines.setMedicationName(row, name);
    clearError(QStringLiteral("lines"));
    emit changed();
}

void ConsultationFormController::setQuantity(int row, const QString& quantity)
{
    m_lines.setQuantity(row, quantity);
    clearError(QStringLiteral("lines"));
    emit changed();
}

void ConsultationFormController::setDuration(int row, const QString& duration)
{
    m_lines.setDuration(row, duration);
    clearError(QStringLiteral("lines"));
    emit changed();
}

void ConsultationFormController::show(const Consultation& consultation)
{
    m_original = consultation;
    m_date = formDate(consultation.date);
    m_symptoms = consultation.symptoms;
    m_diseases = consultation.diseases;
    m_lines.setLines(consultation.lines);
    setErrors({});
    emit loaded();
    emit changed();
}

void ConsultationFormController::showSaved(const Consultation& stored)
{
    m_original = stored;
    m_date = formDate(stored.date);
    m_lines.markSaved(stored.lines);
    setErrors({});
    emit loaded();
    emit changed();
}

void ConsultationFormController::setErrors(const QVariantMap& errors)
{
    if (errors != m_errors) {
        m_errors = errors;
        emit errorsChanged();
    }
}

Consultation ConsultationFormController::current() const
{
    Consultation c = m_original; // keeps the ids and timestamps
    c.date = parseFormDate(m_date);
    c.symptoms = m_symptoms;
    c.diseases = m_diseases;
    c.lines = m_lines.lines();
    return c;
}

} // namespace notamed::app

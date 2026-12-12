#include "ConsultationListModel.h"

#include "AppServices.h"
#include "FormDates.h"

namespace notamed::app {

ConsultationListModel::ConsultationListModel(QObject* parent)
    : QAbstractListModel(parent)
{
    connect(AppServices::instance(), &AppServices::consultationsChanged, this,
            &ConsultationListModel::reload);
    // Medications are shown by name: a renamed one shows its new name.
    connect(AppServices::instance(), &AppServices::medicationsChanged, this,
            &ConsultationListModel::reload);
}

int ConsultationListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant ConsultationListModel::data(const QModelIndex& index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const core::Consultation& c = m_consultations[static_cast<std::size_t>(index.row())];
    switch (role) {
    case ConsultationIdRole:
        return c.id.toString(QUuid::WithoutBraces);
    case DateRole:
        return formDate(c.date);
    case DiseasesRole:
        return c.diseases.simplified();
    case SymptomsRole:
        return c.symptoms.simplified();
    case MedicationsRole: {
        QStringList names;
        for (const core::ConsultationLine& line : c.lines) {
            names << line.medicationName;
        }
        return names.join(QStringLiteral(", "));
    }
    default:
        return {};
    }
}

QHash<int, QByteArray> ConsultationListModel::roleNames() const
{
    return {{ConsultationIdRole, "consultationId"},
            {DateRole, "date"},
            {DiseasesRole, "diseases"},
            {SymptomsRole, "symptoms"},
            {MedicationsRole, "medications"}};
}

void ConsultationListModel::setPatientId(const QString& patientId)
{
    if (patientId == m_patientId) {
        return;
    }
    m_patientId = patientId;
    emit patientIdChanged();
    reload();
}

void ConsultationListModel::reload()
{
    std::vector<core::Consultation> consultations;
    if (!m_patientId.isEmpty()) {
        try {
            consultations = AppServices::instance()->consultations().listForPatient(
                QUuid::fromString(m_patientId));
        } catch (const data::DataError& e) {
            qWarning("Cannot list consultations: %s", e.what());
        }
    }
    const int before = count();
    beginResetModel();
    m_consultations = std::move(consultations);
    endResetModel();
    if (count() != before) {
        emit countChanged();
    }
}

} // namespace notamed::app

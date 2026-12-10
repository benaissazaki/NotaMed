#include "PatientListModel.h"

#include "AppServices.h"
#include "FormDates.h"
#include "core/text/SearchNormalizer.h"

#include <QDate>

namespace cabinet::app {

PatientListModel::PatientListModel(QObject* parent)
    : QAbstractListModel(parent)
{
    connect(AppServices::instance(), &AppServices::patientsChanged, this,
            &PatientListModel::reload);
    reload();
}

int PatientListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant PatientListModel::data(const QModelIndex& index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const core::Patient& p = m_patients[static_cast<std::size_t>(index.row())];
    switch (role) {
    case PatientIdRole:
        return p.id.toString(QUuid::WithoutBraces);
    case LastNameRole:
        return p.lastName;
    case FirstNameRole:
        return p.firstName;
    case BirthDateRole:
        return formDate(p.birthDate);
    case AgeRole:
        return core::ageOn(p.birthDate, QDate::currentDate());
    case PhoneRole:
        return p.phone;
    case InitialRole:
        return core::initialOf(core::searchText(p));
    default:
        return {};
    }
}

QHash<int, QByteArray> PatientListModel::roleNames() const
{
    return {
        {PatientIdRole, "patientId"}, {LastNameRole, "lastName"}, {FirstNameRole, "firstName"},
        {BirthDateRole, "birthDate"}, {AgeRole, "age"},           {PhoneRole, "phone"},
        {InitialRole, "initial"},
    };
}

void PatientListModel::setSearch(const QString& search)
{
    if (search == m_search) {
        return;
    }
    m_search = search;
    emit searchChanged();
    reload();
}

QString PatientListModel::patientIdAt(int row) const
{
    return row >= 0 && row < count()
               ? m_patients[static_cast<std::size_t>(row)].id.toString(QUuid::WithoutBraces)
               : QString();
}

void PatientListModel::reload()
{
    std::vector<core::Patient> patients;
    try {
        patients = AppServices::instance()->patients().list(m_search);
    } catch (const data::DataError& e) {
        qWarning("Cannot list patients: %s", e.what());
    }
    const int before = count();
    beginResetModel();
    m_patients = std::move(patients);
    endResetModel();
    if (count() != before) {
        emit countChanged();
    }
}

} // namespace cabinet::app

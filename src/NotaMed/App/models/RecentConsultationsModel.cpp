#include "RecentConsultationsModel.h"

#include "AppServices.h"

#include <QDate>
#include <QLocale>

namespace notamed::app {

namespace {

QString dayText(const QDate& date)
{
    const QDate today = QDate::currentDate();
    if (date == today) {
        return RecentConsultationsModel::tr("Today");
    }
    if (date == today.addDays(-1)) {
        return RecentConsultationsModel::tr("Yesterday");
    }
    return QLocale().toString(date, QStringLiteral("dddd d MMMM yyyy"));
}

} // namespace

RecentConsultationsModel::RecentConsultationsModel(QObject* parent)
    : QAbstractListModel(parent)
{
    connect(AppServices::instance(), &AppServices::consultationsChanged, this,
            &RecentConsultationsModel::reload);
    connect(AppServices::instance(), &AppServices::patientsChanged, this,
            &RecentConsultationsModel::reload);
    reload();
}

int RecentConsultationsModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant RecentConsultationsModel::data(const QModelIndex& index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const data::RecentConsultation& c = m_consultations[static_cast<std::size_t>(index.row())];
    switch (role) {
    case PatientIdRole:
        return patientIdAt(index.row());
    case LastNameRole:
        return c.lastName;
    case FirstNameRole:
        return c.firstName;
    case DayRole:
        return dayText(c.date);
    case SummaryRole: {
        const QString diseases = c.diseases.simplified();
        return diseases.isEmpty() ? c.symptoms.simplified() : diseases;
    }
    default:
        return {};
    }
}

QHash<int, QByteArray> RecentConsultationsModel::roleNames() const
{
    return {{PatientIdRole, "patientId"},
            {LastNameRole, "lastName"},
            {FirstNameRole, "firstName"},
            {DayRole, "day"},
            {SummaryRole, "summary"}};
}

QString RecentConsultationsModel::patientIdAt(int row) const
{
    return row >= 0 && row < count()
               ? m_consultations[static_cast<std::size_t>(row)].patientId.toString(
                     QUuid::WithoutBraces)
               : QString();
}

void RecentConsultationsModel::reload()
{
    std::vector<data::RecentConsultation> consultations;
    try {
        consultations = AppServices::instance()->consultations().recent(kLimit);
    } catch (const data::DataError& e) {
        qWarning("Cannot list the recent consultations: %s", e.what());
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

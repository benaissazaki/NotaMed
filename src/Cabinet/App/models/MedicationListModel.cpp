#include "MedicationListModel.h"

#include "AppServices.h"

namespace cabinet::app {

MedicationListModel::MedicationListModel(QObject* parent)
    : QAbstractListModel(parent)
{
    connect(AppServices::instance(), &AppServices::medicationsChanged, this,
            &MedicationListModel::reload);
    reload();
}

int MedicationListModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant MedicationListModel::data(const QModelIndex& index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const core::Medication& m = m_medications[static_cast<std::size_t>(index.row())];
    switch (role) {
    case MedicationIdRole:
        return m.id.toString(QUuid::WithoutBraces);
    case NameRole:
        return m.name;
    case InitialRole: {
        const QString text = core::searchText(m);
        const QChar first = text.isEmpty() ? QChar() : text.front();
        return first.isLetter() ? QString(first.toUpper()) : QStringLiteral("#");
    }
    default:
        return {};
    }
}

QHash<int, QByteArray> MedicationListModel::roleNames() const
{
    return {{MedicationIdRole, "medicationId"}, {NameRole, "name"}, {InitialRole, "initial"}};
}

void MedicationListModel::setSearch(const QString& search)
{
    if (search == m_search) {
        return;
    }
    m_search = search;
    emit searchChanged();
    reload();
}

QString MedicationListModel::medicationIdAt(int row) const
{
    return row >= 0 && row < count()
               ? m_medications[static_cast<std::size_t>(row)].id.toString(QUuid::WithoutBraces)
               : QString();
}

void MedicationListModel::reload()
{
    std::vector<core::Medication> medications;
    try {
        medications = AppServices::instance()->medications().list(m_search);
    } catch (const data::DataError& e) {
        qWarning("Cannot list medications: %s", e.what());
    }
    const int before = count();
    beginResetModel();
    m_medications = std::move(medications);
    endResetModel();
    if (count() != before) {
        emit countChanged();
    }
}

} // namespace cabinet::app

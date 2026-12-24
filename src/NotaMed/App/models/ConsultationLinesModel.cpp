#include "ConsultationLinesModel.h"

#include "AppServices.h"

#include <algorithm>

namespace notamed::app {

int ConsultationLinesModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_rows.size());
}

QVariant ConsultationLinesModel::data(const QModelIndex& index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const Row& row = m_rows[static_cast<std::size_t>(index.row())];
    switch (role) {
    case MedicationNameRole:
        return row.medicationName;
    case QuantityRole:
        return row.quantity;
    case DurationRole:
        return row.duration;
    case KnownRole:
        return row.known;
    case ErrorRole:
        return row.error;
    default:
        return {};
    }
}

QHash<int, QByteArray> ConsultationLinesModel::roleNames() const
{
    return {{MedicationNameRole, "medicationName"},
            {QuantityRole, "quantity"},
            {DurationRole, "duration"},
            {KnownRole, "known"},
            {ErrorRole, "error"}};
}

std::vector<core::ConsultationLine> ConsultationLinesModel::lines() const
{
    std::vector<core::ConsultationLine> lines;
    lines.reserve(m_rows.size());
    for (const Row& row : m_rows) {
        lines.push_back({.medicationId = {},
                         .medicationName = row.medicationName,
                         .quantity = row.quantity,
                         .duration = row.duration});
    }
    return lines;
}

bool ConsultationLinesModel::hasNewMedications() const
{
    return std::ranges::any_of(m_rows, [](const Row& row) {
        return !row.known && !row.medicationName.trimmed().isEmpty();
    });
}

void ConsultationLinesModel::setLines(const std::vector<core::ConsultationLine>& lines)
{
    beginResetModel();
    m_rows.clear();
    for (const core::ConsultationLine& line : lines) {
        m_rows.push_back({.medicationName = line.medicationName,
                          .quantity = line.quantity,
                          .duration = line.duration,
                          .known = !line.medicationId.isNull() || isKnown(line.medicationName),
                          .error = {}});
    }
    endResetModel();
}

void ConsultationLinesModel::markSaved(const std::vector<core::ConsultationLine>& saved)
{
    auto line = saved.begin();
    for (int row = 0; row < rowCount() && line != saved.end(); ++row) {
        const QString typed = m_rows[static_cast<std::size_t>(row)].medicationName.simplified();
        if (typed.isEmpty()) {
            continue; // empty lines are not stored
        }
        if (typed != line->medicationName || !m_rows[static_cast<std::size_t>(row)].known) {
            setMedicationName(row, line->medicationName);
        }
        ++line;
    }
}

void ConsultationLinesModel::append()
{
    const int row = rowCount();
    beginInsertRows({}, row, row);
    m_rows.emplace_back();
    endInsertRows();
}

void ConsultationLinesModel::remove(int row)
{
    if (!valid(row)) {
        return;
    }
    beginRemoveRows({}, row, row);
    m_rows.erase(m_rows.begin() + row);
    endRemoveRows();
}

void ConsultationLinesModel::setMedicationName(int row, const QString& name)
{
    if (!valid(row)) {
        return;
    }
    Row& r = m_rows[static_cast<std::size_t>(row)];
    r.medicationName = name;
    r.known = isKnown(name);
    r.error.clear();
    changed(row, {MedicationNameRole, KnownRole, ErrorRole});
}

void ConsultationLinesModel::setQuantity(int row, const QString& quantity)
{
    if (!valid(row)) {
        return;
    }
    Row& r = m_rows[static_cast<std::size_t>(row)];
    r.quantity = quantity;
    r.error.clear();
    changed(row, {QuantityRole, ErrorRole});
}

void ConsultationLinesModel::setDuration(int row, const QString& duration)
{
    if (!valid(row)) {
        return;
    }
    Row& r = m_rows[static_cast<std::size_t>(row)];
    r.duration = duration;
    r.error.clear();
    changed(row, {DurationRole, ErrorRole});
}

void ConsultationLinesModel::setError(int row, const QString& error)
{
    if (!valid(row)) {
        return;
    }
    m_rows[static_cast<std::size_t>(row)].error = error;
    changed(row, {ErrorRole});
}

void ConsultationLinesModel::clearErrors()
{
    for (int row = 0; row < rowCount(); ++row) {
        if (!m_rows[static_cast<std::size_t>(row)].error.isEmpty()) {
            setError(row, {});
        }
    }
}

bool ConsultationLinesModel::isKnown(const QString& name)
{
    if (name.trimmed().isEmpty()) {
        return false;
    }
    try {
        return AppServices::instance()->medications().findByName(name).has_value();
    } catch (const data::DataError& e) {
        qWarning("Cannot look up medication: %s", e.what());
        return false;
    }
}

void ConsultationLinesModel::changed(int row, const QList<int>& roles)
{
    emit dataChanged(index(row), index(row), roles);
}

} // namespace notamed::app

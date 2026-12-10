#pragma once

#include "core/domain/Medication.h"

#include <QAbstractListModel>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <vector>

namespace cabinet::app {

// Medications matching `search`, sorted by name. Reads only; reloads when medications change.
class MedicationListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY searchChanged FINAL)
    Q_PROPERTY(int count READ count NOTIFY countChanged FINAL)

public:
    enum Role
    {
        MedicationIdRole = Qt::UserRole + 1,
        NameRole,
        InitialRole, // the heading the name sorts under: "E" for "Éfferalgan", "#" for "5-FU"
    };

    explicit MedicationListModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] QString search() const { return m_search; }
    void setSearch(const QString& search);
    [[nodiscard]] int count() const { return static_cast<int>(m_medications.size()); }

    // The id of the medication on `row`, "" when out of range.
    Q_INVOKABLE [[nodiscard]] QString medicationIdAt(int row) const;

signals:
    void searchChanged();
    void countChanged();

private:
    void reload();

    QString m_search;
    std::vector<core::Medication> m_medications;
};

} // namespace cabinet::app

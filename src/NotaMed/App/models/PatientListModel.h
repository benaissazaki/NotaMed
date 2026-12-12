#pragma once

#include "core/domain/Patient.h"

#include <QAbstractListModel>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <vector>

namespace notamed::app {

// Patients matching `search`, sorted by name. Reads only; reloads when patients change.
class PatientListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY searchChanged FINAL)
    Q_PROPERTY(int count READ count NOTIFY countChanged FINAL)

public:
    enum Role
    {
        PatientIdRole = Qt::UserRole + 1,
        LastNameRole,
        FirstNameRole,
        BirthDateRole, // "12/03/1950", "" when unknown
        AgeRole,       // full years, -1 when unknown
        PhoneRole,
        InitialRole, // the heading the last name sorts under: "E" for "Élias"
    };

    explicit PatientListModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] QString search() const { return m_search; }
    void setSearch(const QString& search);
    [[nodiscard]] int count() const { return static_cast<int>(m_patients.size()); }

    // The id of the patient on `row`, "" when out of range.
    Q_INVOKABLE [[nodiscard]] QString patientIdAt(int row) const;

signals:
    void searchChanged();
    void countChanged();

private:
    void reload();

    QString m_search;
    std::vector<core::Patient> m_patients;
};

} // namespace notamed::app

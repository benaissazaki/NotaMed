#pragma once

#include "core/domain/Consultation.h"

#include <QAbstractListModel>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <vector>

namespace notamed::app {

// A patient's consultations, newest first. Reads only; reloads when consultations or
// medications change.
class ConsultationListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString patientId READ patientId WRITE setPatientId NOTIFY patientIdChanged FINAL)
    Q_PROPERTY(int count READ count NOTIFY countChanged FINAL)

public:
    enum Role
    {
        ConsultationIdRole = Qt::UserRole + 1,
        DateRole,        // "12/03/2026"
        DiseasesRole,    // on one line
        SymptomsRole,    // on one line
        MedicationsRole, // "Doliprane 1000 mg, Spasfon"
    };

    explicit ConsultationListModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] QString patientId() const { return m_patientId; }
    void setPatientId(const QString& patientId);
    [[nodiscard]] int count() const { return static_cast<int>(m_consultations.size()); }

signals:
    void patientIdChanged();
    void countChanged();

private:
    void reload();

    QString m_patientId;
    std::vector<core::Consultation> m_consultations;
};

} // namespace notamed::app

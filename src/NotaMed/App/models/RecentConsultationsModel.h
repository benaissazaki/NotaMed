#pragma once

#include "data/repositories/ConsultationRepository.h"

#include <QAbstractListModel>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <vector>

namespace notamed::app {

// The latest consultations of all patients, newest first, for the home page. Reads only;
// reloads when consultations or patients change.
class RecentConsultationsModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int count READ count NOTIFY countChanged FINAL)

public:
    static constexpr int kLimit = 30;

    enum Role
    {
        PatientIdRole = Qt::UserRole + 1,
        LastNameRole,
        FirstNameRole,
        DayRole,     // "Today", "Yesterday" or "Thursday 10 December 2026"
        SummaryRole, // the diagnosis, else the symptoms, on one line
    };

    explicit RecentConsultationsModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] int count() const { return static_cast<int>(m_consultations.size()); }
    // The patient at `row`, or "" for no such row.
    Q_INVOKABLE [[nodiscard]] QString patientIdAt(int row) const;

signals:
    void countChanged();

private:
    void reload();

    std::vector<data::RecentConsultation> m_consultations;
};

} // namespace notamed::app

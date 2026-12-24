#pragma once

#include "core/domain/Consultation.h"

#include <QAbstractListModel>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <vector>

namespace notamed::app {

// The medication lines of the consultation being edited, as typed. Owned and changed by
// ConsultationFormController; QML reads it.
class ConsultationLinesModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Use ConsultationFormController.lines")

public:
    enum Role
    {
        MedicationNameRole = Qt::UserRole + 1,
        QuantityRole,
        DurationRole,
        KnownRole, // the medication is already in the list (false while the name is empty)
        ErrorRole, // "" when the line is fine
    };

    using QAbstractListModel::QAbstractListModel;

    [[nodiscard]] int rowCount(const QModelIndex& parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    // The lines as typed (medication ids not set).
    [[nodiscard]] std::vector<core::ConsultationLine> lines() const;
    // Some line names a medication that is not in the list yet.
    [[nodiscard]] bool hasNewMedications() const;
    void setLines(const std::vector<core::ConsultationLine>& lines);
    // After a save that stored `saved`: shows each medication's name as stored. The lines
    // stay in place, with what is being typed.
    void markSaved(const std::vector<core::ConsultationLine>& saved);
    void append();
    void remove(int row);
    void setMedicationName(int row, const QString& name);
    void setQuantity(int row, const QString& quantity);
    void setDuration(int row, const QString& duration);
    void setError(int row, const QString& error);
    void clearErrors();

private:
    struct Row
    {
        QString medicationName;
        QString quantity;
        QString duration;
        bool known = false;
        QString error;
    };

    [[nodiscard]] static bool isKnown(const QString& name);
    [[nodiscard]] bool valid(int row) const { return row >= 0 && row < rowCount(); }
    void changed(int row, const QList<int>& roles);

    std::vector<Row> m_rows;
};

} // namespace notamed::app

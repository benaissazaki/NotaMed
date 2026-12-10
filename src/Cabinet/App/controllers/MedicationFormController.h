#pragma once

#include "core/domain/Medication.h"

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace cabinet::app {

// The medication being added or renamed. save() stores it, or fills `errors`
// (field -> message).
class MedicationFormController : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString name MEMBER m_name NOTIFY changed FINAL)

    Q_PROPERTY(QString medicationId READ medicationId NOTIFY loaded FINAL) // "" for a new one
    Q_PROPERTY(bool isNew READ isNew NOTIFY loaded FINAL)
    Q_PROPERTY(bool modified READ modified NOTIFY changed FINAL)
    // Field name -> message; "form" for a problem that is not about one field.
    Q_PROPERTY(QVariantMap errors READ errors NOTIFY errorsChanged FINAL)

public:
    explicit MedicationFormController(QObject* parent = nullptr);

    [[nodiscard]] QString medicationId() const;
    [[nodiscard]] bool isNew() const { return m_original.id.isNull(); }
    [[nodiscard]] bool modified() const { return m_name != m_original.name; }
    [[nodiscard]] QVariantMap errors() const { return m_errors; }

    Q_INVOKABLE void startNew();
    Q_INVOKABLE void load(const QString& id);
    // Stores the medication; returns false and fills `errors` when it cannot.
    Q_INVOKABLE bool save();
    // Deletes the loaded medication, emits `removed`, then empties the form.
    Q_INVOKABLE bool remove();
    Q_INVOKABLE void clearError(const QString& field);

signals:
    void changed();
    void loaded();
    void errorsChanged();
    void saved(const QString& id);
    void removed();

private:
    void show(const core::Medication& medication);
    void setErrors(const QVariantMap& errors);

    QString m_name;
    core::Medication m_original; // as loaded or saved
    QVariantMap m_errors;
};

} // namespace cabinet::app

#pragma once

#include "core/domain/Patient.h"

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace cabinet::app {

// The patient being created or edited. Fields hold the text as typed (dates as
// DD/MM/YYYY); save() checks and stores them, or fills `errors` (field -> message).
class PatientFormController : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString lastName MEMBER m_lastName NOTIFY changed FINAL)
    Q_PROPERTY(QString firstName MEMBER m_firstName NOTIFY changed FINAL)
    Q_PROPERTY(QString birthDate MEMBER m_birthDate NOTIFY changed FINAL)
    Q_PROPERTY(QString address MEMBER m_address NOTIFY changed FINAL)
    Q_PROPERTY(QString phone MEMBER m_phone NOTIFY changed FINAL)
    Q_PROPERTY(QString insertionDate MEMBER m_insertionDate NOTIFY changed FINAL)
    // Full years from the birth date as typed; -1 while it is incomplete.
    Q_PROPERTY(int age READ age NOTIFY changed FINAL)

    Q_PROPERTY(QString patientId READ patientId NOTIFY loaded FINAL) // "" for a new patient
    Q_PROPERTY(bool isNew READ isNew NOTIFY loaded FINAL)
    Q_PROPERTY(bool modified READ modified NOTIFY changed FINAL)
    // Field name -> message; "form" for a problem that is not about one field.
    Q_PROPERTY(QVariantMap errors READ errors NOTIFY errorsChanged FINAL)

public:
    explicit PatientFormController(QObject* parent = nullptr);

    [[nodiscard]] int age() const;
    [[nodiscard]] QString patientId() const;
    [[nodiscard]] bool isNew() const { return m_id.isNull(); }
    [[nodiscard]] bool modified() const;
    [[nodiscard]] QVariantMap errors() const { return m_errors; }

    // An empty form; the insertion date is today.
    Q_INVOKABLE void startNew();
    Q_INVOKABLE void load(const QString& id);
    // Back to the last loaded or saved values.
    Q_INVOKABLE void discard();
    // Stores the patient; returns false and fills `errors` when it cannot.
    Q_INVOKABLE bool save();
    // Deletes the loaded patient, emits `removed`, then empties the form.
    Q_INVOKABLE bool remove();
    Q_INVOKABLE void clearError(const QString& field);

signals:
    void changed();
    void loaded();
    void errorsChanged();
    void saved(const QString& id);
    void removed();

private:
    void show(const core::Patient& patient);
    // After a save: the address keeps its text and cursor, as the user may go on typing.
    void showSaved(const core::Patient& stored);
    void setErrors(const QVariantMap& errors);
    [[nodiscard]] core::Patient current() const;

    QUuid m_id;
    QString m_lastName;
    QString m_firstName;
    QString m_birthDate;
    QString m_address;
    QString m_phone;
    QString m_insertionDate;
    core::Patient m_original; // as loaded or saved, to tell whether the form is modified
    QVariantMap m_errors;
};

} // namespace cabinet::app

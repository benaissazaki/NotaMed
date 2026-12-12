#pragma once

#include "ConsultationLinesModel.h"
#include "core/domain/Consultation.h"

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace cabinet::app {

// The consultation being created or edited, for one patient. Fields hold the text as typed
// (the date as DD/MM/YYYY); save() checks and stores them, adding unknown medications to
// the list, or fills `errors` (field -> message) and the lines' errors.
class ConsultationFormController : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString date MEMBER m_date NOTIFY changed FINAL)
    Q_PROPERTY(QString symptoms MEMBER m_symptoms NOTIFY changed FINAL)
    Q_PROPERTY(QString diseases MEMBER m_diseases NOTIFY changed FINAL)
    Q_PROPERTY(cabinet::app::ConsultationLinesModel* lines READ lines CONSTANT FINAL)

    Q_PROPERTY(QString consultationId READ consultationId NOTIFY loaded FINAL) // "" when new
    Q_PROPERTY(QString patientId READ patientId NOTIFY loaded FINAL)
    Q_PROPERTY(bool isNew READ isNew NOTIFY loaded FINAL)
    Q_PROPERTY(bool modified READ modified NOTIFY changed FINAL)
    // Some line names a medication: there is something to prescribe.
    Q_PROPERTY(bool hasMedications READ hasMedications NOTIFY changed FINAL)
    // Field name -> message; "form" for a problem that is not about one field.
    Q_PROPERTY(QVariantMap errors READ errors NOTIFY errorsChanged FINAL)

public:
    explicit ConsultationFormController(QObject* parent = nullptr);

    [[nodiscard]] ConsultationLinesModel* lines() { return &m_lines; }
    [[nodiscard]] QString consultationId() const;
    [[nodiscard]] QString patientId() const;
    [[nodiscard]] bool isNew() const { return m_original.id.isNull(); }
    [[nodiscard]] bool modified() const;
    [[nodiscard]] bool hasMedications() const;
    [[nodiscard]] QVariantMap errors() const { return m_errors; }

    // A new consultation for the patient, dated today, with one empty medication line.
    Q_INVOKABLE void startNew(const QString& patientId);
    // Returns false, leaving the form empty, when the consultation cannot be read.
    Q_INVOKABLE bool load(const QString& id);
    // Back to the last loaded or saved values.
    Q_INVOKABLE void discard();
    // Stores the consultation; returns false and fills the errors when it cannot.
    Q_INVOKABLE bool save();
    // Deletes the loaded consultation, emits `removed`, then empties the form.
    Q_INVOKABLE bool remove();
    Q_INVOKABLE void clearError(const QString& field);

    Q_INVOKABLE void addLine();
    Q_INVOKABLE void removeLine(int row);
    Q_INVOKABLE void setMedicationName(int row, const QString& name);
    Q_INVOKABLE void setQuantity(int row, const QString& quantity);

signals:
    void changed();
    void loaded();
    void errorsChanged();
    void saved(const QString& id);
    void removed();

private:
    void show(const core::Consultation& consultation);
    // After a save: the fields keep their text and cursor, as the user may go on typing.
    void showSaved(const core::Consultation& stored);
    void setErrors(const QVariantMap& errors);
    [[nodiscard]] core::Consultation current() const;

    QString m_date;
    QString m_symptoms;
    QString m_diseases;
    ConsultationLinesModel m_lines;
    core::Consultation m_original; // as loaded or saved, to tell whether the form is modified
    QVariantMap m_errors;
};

} // namespace cabinet::app

#pragma once

#include "data/repositories/MedicationRepository.h"

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

namespace notamed::app {

// Takes the official medications out of the list, for a doctor who only wants their own, or puts
// them back. Those already prescribed always stay.
class OfficialMedicationsController : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    // How many remove() takes out, and how many it leaves because they were prescribed.
    Q_PROPERTY(int unused READ unused NOTIFY changed FINAL)
    Q_PROPERTY(int prescribed READ prescribed NOTIFY changed FINAL)
    // Whether the list was taken out.
    Q_PROPERTY(bool removed READ removed NOTIFY changed FINAL)
    // Why the last action failed; "" when it did not.
    Q_PROPERTY(QString error READ error NOTIFY changed FINAL)

public:
    explicit OfficialMedicationsController(QObject* parent = nullptr);

    [[nodiscard]] int unused() const { return m_official.unused; }
    [[nodiscard]] int prescribed() const { return m_official.prescribed; }
    [[nodiscard]] bool removed() const { return m_official.removed; }
    [[nodiscard]] QString error() const { return m_error; }

    Q_INVOKABLE bool remove();
    Q_INVOKABLE bool restore();

signals:
    void changed();

private:
    void reload();

    data::OfficialMedications m_official;
    QString m_error;
};

} // namespace notamed::app

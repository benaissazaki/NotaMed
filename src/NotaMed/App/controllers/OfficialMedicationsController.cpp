#include "OfficialMedicationsController.h"

#include "AppServices.h"

namespace notamed::app {

OfficialMedicationsController::OfficialMedicationsController(QObject* parent)
    : QObject(parent)
{
    const AppServices* services = AppServices::instance();
    connect(services, &AppServices::medicationsChanged, this,
            &OfficialMedicationsController::reload);
    connect(services, &AppServices::consultationsChanged, this,
            &OfficialMedicationsController::reload);
    reload();
}

bool OfficialMedicationsController::remove()
{
    try {
        const int count = AppServices::instance()->medications().removeOfficial();
        qInfo("Official medications removed: %d", count);
    } catch (const std::exception& e) {
        qWarning("Cannot remove the official medications: %s", e.what());
        m_error = tr("The list could not be removed. Nothing was changed.");
        emit changed();
        return false;
    }
    m_error.clear();
    AppServices::instance()->notifyMedicationsChanged();
    return true;
}

bool OfficialMedicationsController::restore()
{
    try {
        const int count = AppServices::instance()->medications().restoreOfficial();
        qInfo("Official medications put back: %d", count);
    } catch (const std::exception& e) {
        qWarning("Cannot put the official medications back: %s", e.what());
        m_error = tr("The list could not be put back. Nothing was changed.");
        emit changed();
        return false;
    }
    m_error.clear();
    AppServices::instance()->notifyMedicationsChanged();
    return true;
}

void OfficialMedicationsController::reload()
{
    try {
        m_official = AppServices::instance()->medications().official();
    } catch (const data::DataError& e) {
        qWarning("Cannot count the official medications: %s", e.what());
    }
    emit changed();
}

} // namespace notamed::app

#pragma once

#include "BackupManager.h"
#include "LicenseManager.h"
#include "data/FileStore.h"
#include "data/repositories/ConsultationRepository.h"
#include "data/repositories/MedicationRepository.h"
#include "data/repositories/PatientRepository.h"
#include "data/repositories/PracticeRepository.h"

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

class QJSEngine;
class QQmlEngine;

namespace cabinet::data {
class Database;
}

namespace cabinet::app {

// Application-wide services: the open database and the data folder. Add each feature's
// repositories here (as members built from the database) and a notify…Changed() method
// plus signal per kind of data, so list models and controllers refresh.
//
// Created by main() (or a test) before QML is loaded, then exposed to QML as a singleton.
class AppServices : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // Whether the first-run flow (welcome, onboarding) is done.
    Q_PROPERTY(bool onboarded READ onboarded NOTIFY onboardedChanged FINAL)
    Q_PROPERTY(QString filesDirectory READ filesDirectory CONSTANT FINAL)
    Q_PROPERTY(cabinet::app::LicenseManager* license READ license CONSTANT FINAL)
    Q_PROPERTY(cabinet::app::BackupManager* backups READ backups CONSTANT FINAL)

public:
    // Copies of the user's files go in `filesDirectory` (see data::FileStore). The licence is
    // checked against `licensePublicKey` (32 bytes); empty means no licence is required.
    // Create it after migrations: an unlicensed app opens the database read-only.
    AppServices(data::Database& db, QString filesDirectory, QByteArray licensePublicKey = {},
                QObject* parent = nullptr);
    ~AppServices() override;

    // The instance used by QML and by C++ types created from QML.
    static void setInstance(AppServices* services);
    [[nodiscard]] static AppServices* instance();
    static AppServices* create(QQmlEngine* qmlEngine, QJSEngine* jsEngine);

    [[nodiscard]] data::Database& database() { return m_db; }
    [[nodiscard]] QString filesDirectory() const { return m_filesDirectory; }

    [[nodiscard]] LicenseManager* license() { return &m_license; }
    [[nodiscard]] BackupManager* backups() { return &m_backups; }

    [[nodiscard]] data::PatientRepository& patients() { return m_patients; }
    // Call after any change to patients, so lists refresh.
    void notifyPatientsChanged() { emit patientsChanged(); }

    [[nodiscard]] data::MedicationRepository& medications() { return m_medications; }
    // Call after any change to medications, so lists refresh.
    void notifyMedicationsChanged() { emit medicationsChanged(); }

    [[nodiscard]] data::ConsultationRepository& consultations() { return m_consultations; }
    [[nodiscard]] data::PracticeRepository& practice() { return m_practice; }
    // Images the user chose (the practice's logo): PNG or JPEG.
    [[nodiscard]] const data::FileStore& images() const { return m_images; }
    // Call after any change to consultations, so lists refresh.
    void notifyConsultationsChanged() { emit consultationsChanged(); }

    [[nodiscard]] bool onboarded() const;
    Q_INVOKABLE void completeOnboarding();

signals:
    void onboardedChanged();
    void patientsChanged();
    void medicationsChanged();
    void consultationsChanged();

private:
    data::Database& m_db;
    QString m_filesDirectory;
    LicenseManager m_license;
    data::PatientRepository m_patients;
    data::MedicationRepository m_medications;
    data::ConsultationRepository m_consultations;
    data::PracticeRepository m_practice;
    data::FileStore m_images;
    BackupManager m_backups; // after m_images: backs up its folder
};

} // namespace cabinet::app

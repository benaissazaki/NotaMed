#include "AppServices.h"

#include "data/Database.h"

#include <QCoreApplication>
#include <QQmlEngine>
#include <QSettings>
#include <QSysInfo>

#include <utility>

namespace notamed::app {

namespace {

AppServices* s_instance = nullptr;
const auto kOnboardedKey = QStringLiteral("app/onboarded");
constexpr qint64 kMaxImageSize = qint64{10} * 1024 * 1024; // 10 MB: a logo, not a photo album

} // namespace

AppServices::AppServices(data::Database& db, QString filesDirectory, QByteArray licensePublicKey,
                         QObject* parent)
    : QObject(parent)
    , m_db(db)
    , m_filesDirectory(std::move(filesDirectory))
    , m_license(db, m_filesDirectory, QCoreApplication::applicationName(),
                std::move(licensePublicKey), QSysInfo::machineUniqueId())
    , m_patients(db.connection())
    , m_medications(db.connection())
    , m_consultations(db.connection())
    , m_practice(db.connection())
    , m_images(m_filesDirectory + QStringLiteral("/images"),
               {QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("jpeg")},
               kMaxImageSize)
    , m_backups(db, m_images.directory(), m_filesDirectory + QStringLiteral("/backups"))
{
    connect(&m_backups, &BackupManager::restored, this, [this] {
        emit patientsChanged();
        emit medicationsChanged();
        emit consultationsChanged();
    });
}

AppServices::~AppServices()
{
    if (s_instance == this) {
        s_instance = nullptr;
    }
}

void AppServices::setInstance(AppServices* services)
{
    s_instance = services;
}

AppServices* AppServices::instance()
{
    return s_instance;
}

AppServices* AppServices::create(QQmlEngine* /*qmlEngine*/, QJSEngine* /*jsEngine*/)
{
    Q_ASSERT_X(s_instance, "AppServices", "setInstance() must be called before loading QML");
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}

bool AppServices::onboarded() const
{
    return QSettings().value(kOnboardedKey, false).toBool();
}

void AppServices::completeOnboarding()
{
    if (!onboarded()) {
        QSettings().setValue(kOnboardedKey, true);
        emit onboardedChanged();
    }
}

} // namespace notamed::app

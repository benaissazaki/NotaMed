#include "LicenseManager.h"

#include "FormDates.h"
#include "data/Database.h"

#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QSettings>

#include <algorithm>
#include <utility>

namespace cabinet::app {

namespace {

constexpr QLatin1StringView kWarnDaysKey("license/warnDays");
constexpr int kDefaultWarnDays = 30;

} // namespace

LicenseManager::LicenseManager(data::Database& db, QString filesDirectory, QString product,
                               QByteArray publicKey, QByteArray machineId, QObject* parent)
    : QObject(parent)
    , m_db(db)
    , m_filesDirectory(std::move(filesDirectory))
    , m_product(std::move(product))
    , m_publicKey(std::move(publicKey))
    , m_machineCode(core::machineCode(machineId, m_product))
{
    QString saved;
    QFile file(keyPath());
    if (enabled() && file.open(QIODevice::ReadOnly)) {
        saved = QString::fromUtf8(file.readAll());
    }
    apply(check(saved));
}

QString LicenseManager::keyPath() const
{
    return QDir(m_filesDirectory).filePath(QStringLiteral("license.key"));
}

core::LicenseCheck LicenseManager::check(const QString& key) const
{
    return core::checkLicense(key, m_publicKey, m_product, m_machineCode, today());
}

QDate LicenseManager::today() const
{
    return m_today.isValid() ? m_today : QDate::currentDate();
}

QString LicenseManager::statusName(core::LicenseStatus status)
{
    using S = core::LicenseStatus;
    switch (status) {
    case S::Valid:
        return QStringLiteral("valid");
    case S::Missing:
        return QStringLiteral("missing");
    case S::Malformed:
        return QStringLiteral("malformed");
    case S::BadSignature:
        return QStringLiteral("badSignature");
    case S::WrongProduct:
        return QStringLiteral("wrongProduct");
    case S::Expired:
        return QStringLiteral("expired");
    case S::WrongMachine:
        return QStringLiteral("wrongMachine");
    }
    return QStringLiteral("malformed");
}

QString LicenseManager::status() const
{
    return enabled() ? statusName(m_check.status) : QStringLiteral("notRequired");
}

bool LicenseManager::readOnly() const
{
    return enabled() && m_check.status != core::LicenseStatus::Valid;
}

QString LicenseManager::readOnlyText() const
{
    if (!readOnly()) {
        return {};
    }
    if (m_check.status == core::LicenseStatus::Expired) {
        return tr("Read-only: your licence ended on %1. Your data stays available to open, "
                  "print and export.")
            .arg(formDate(expires()));
    }
    return tr("Read-only: no valid licence. Your data stays available to open, print and "
              "export.");
}

bool LicenseManager::endsWithin(int days) const
{
    return enabled() && !readOnly() && expires().isValid() && today().daysTo(expires()) <= days;
}

QString LicenseManager::endingText() const
{
    if (!endingSoon()) {
        return {};
    }
    const int days = static_cast<int>(today().daysTo(expires()));
    if (days == 0) {
        return tr("Your licence ends today.");
    }
    if (days == 1) {
        return tr("Your licence ends tomorrow.");
    }
    return tr("Your licence ends on %1, in %2 days.").arg(formDate(expires())).arg(days);
}

int LicenseManager::warnDays() const
{
    return std::clamp(QSettings().value(kWarnDaysKey, kDefaultWarnDays).toInt(), kMinWarnDays,
                      kMaxWarnDays);
}

void LicenseManager::setWarnDays(int days)
{
    days = std::clamp(days, kMinWarnDays, kMaxWarnDays);
    if (days != warnDays()) {
        QSettings().setValue(kWarnDaysKey, days);
        emit changed();
    }
}

bool LicenseManager::hasFeature(const QString& feature) const
{
    return !enabled() || (m_check.status == core::LicenseStatus::Valid &&
                          m_check.license.features.contains(feature));
}

bool LicenseManager::activate(const QString& key)
{
    if (!enabled()) {
        return false;
    }
    const core::LicenseCheck result = check(key);
    m_lastStatus = statusName(result.status);
    if (result.status != core::LicenseStatus::Valid) {
        return false;
    }
    QDir().mkpath(m_filesDirectory);
    QSaveFile file(keyPath());
    if (!file.open(QIODevice::WriteOnly) || file.write(key.trimmed().toUtf8()) < 0 ||
        !file.commit()) {
        m_lastStatus = QStringLiteral("cannotSave");
        return false;
    }
    QFile::setPermissions(keyPath(), QFile::ReadOwner | QFile::WriteOwner);
    apply(result);
    return true;
}

bool LicenseManager::activateFile(const QUrl& file)
{
    QFile source(file.isLocalFile() ? file.toLocalFile() : file.toString());
    if (!source.open(QIODevice::ReadOnly) || source.size() > 64 * 1024) {
        m_lastStatus = QStringLiteral("malformed");
        return false;
    }
    return activate(QString::fromUtf8(source.readAll()));
}

void LicenseManager::remove()
{
    if (!enabled()) {
        return;
    }
    QFile::remove(keyPath());
    apply(check({}));
}

void LicenseManager::setToday(const QDate& today)
{
    m_today = today;
    QString saved;
    QFile file(keyPath());
    if (enabled() && file.open(QIODevice::ReadOnly)) {
        saved = QString::fromUtf8(file.readAll());
    }
    apply(check(saved));
}

void LicenseManager::apply(const core::LicenseCheck& check)
{
    m_check = check;
    // Every write fails while read-only, whatever part of the app attempts it.
    m_db.connection().exec(readOnly() ? "PRAGMA query_only = ON" : "PRAGMA query_only = OFF");
    emit changed();
}

} // namespace cabinet::app

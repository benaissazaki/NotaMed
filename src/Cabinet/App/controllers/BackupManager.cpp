#include "BackupManager.h"

#include "data/Backups.h"

#include <QFile>
#include <QSettings>

namespace cabinet::app {

namespace {

constexpr QLatin1StringView kLastKey("backup/last");
constexpr QLatin1StringView kFirstStartKey("backup/firstStart");

} // namespace

BackupManager::BackupManager(data::Database& db, QString imagesDirectory, QString fallbackFolder,
                             QObject* parent)
    : QObject(parent)
    , m_db(db)
    , m_imagesDirectory(std::move(imagesDirectory))
    , m_fallbackFolder(std::move(fallbackFolder))
{
}

QDateTime BackupManager::lastBackup() const
{
    return QSettings().value(kLastKey).toDateTime();
}

QString BackupManager::lastBackupText() const
{
    const QDateTime last = lastBackup();
    if (!last.isValid()) {
        return tr("No backup yet.");
    }
    const QString time = last.toString(QStringLiteral("HH:mm"));
    if (last.date() == m_clock().date()) {
        return tr("Last backup: today at %1.").arg(time);
    }
    return tr("Last backup: %1 at %2.").arg(last.toString(QStringLiteral("dd/MM/yyyy")), time);
}

QDateTime BackupManager::awaitedSince() const
{
    const QDateTime last = lastBackup();
    return last.isValid() ? last : QSettings().value(kFirstStartKey).toDateTime();
}

bool BackupManager::overdue() const
{
    const QDateTime since = awaitedSince();
    return since.isValid() && since.date().daysTo(m_clock().date()) >= kOverdueDays;
}

QString BackupManager::overdueText() const
{
    return tr("No backup in the folder %1 since %2.")
        .arg(m_settings.folder(), awaitedSince().toString(QStringLiteral("dd/MM/yyyy")));
}

bool BackupManager::backUpTo(const QString& folder, const QDateTime& now)
{
    try {
        data::writeBackup(m_db, m_imagesDirectory, data::dailyBackupPath(folder, now.date()), now);
        data::pruneBackups(folder, now.date(), m_settings.retention());
        return true;
    } catch (const data::BackupError& e) {
        qWarning("Cannot back up to %s: %s", qPrintable(folder), e.what());
        return false;
    }
}

bool BackupManager::backUpNow()
{
    const QDateTime now = m_clock();
    const QString folder = m_settings.folder();
    const bool reached = backUpTo(folder, now);
    if (reached) {
        QSettings().setValue(kLastKey, now);
        m_error.clear();
    } else if (backUpTo(m_fallbackFolder, now)) {
        m_error = tr("The folder %1 cannot be reached: today's backup was kept on this "
                     "computer, in %2.")
                      .arg(folder, m_fallbackFolder);
    } else {
        m_error = tr("The backup could not be written.");
    }
    emit statusChanged();
    return reached;
}

void BackupManager::backUpIfDue()
{
    QSettings settings;
    if (!settings.contains(kFirstStartKey)) {
        settings.setValue(kFirstStartKey, m_clock());
    }
    if (!QFile::exists(data::dailyBackupPath(m_settings.folder(), m_clock().date()))) {
        backUpNow();
    }
}

} // namespace cabinet::app

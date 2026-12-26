#include "BackupManager.h"

#include "data/Backups.h"
#include "data/Database.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>

namespace notamed::app {

namespace {

constexpr QLatin1StringView kLastKey("backup/last");
constexpr QLatin1StringView kFirstStartKey("backup/firstStart");

// Why `e` stops a restore, for the doctor.
QString refusal(const data::BackupError& e)
{
    switch (e.reason()) {
    case data::BackupError::Reason::NotABackup:
        return BackupManager::tr("This file is not a NotaMed backup.");
    case data::BackupError::Reason::Damaged:
        return BackupManager::tr("This backup is damaged: it cannot be restored.");
    case data::BackupError::Reason::TooNew:
        return BackupManager::tr("This backup comes from a newer version of NotaMed. Update "
                                 "NotaMed to restore it.");
    case data::BackupError::Reason::Locked:
        return BackupManager::tr("This backup is protected by a password.");
    case data::BackupError::Reason::CannotWrite:
        break;
    }
    return BackupManager::tr("The backup could not be restored. Your data was not changed.");
}

QVariantMap result(bool ok, const QString& text)
{
    return {{QStringLiteral("ok"), ok}, {QStringLiteral("text"), text}};
}

} // namespace

BackupManager::BackupManager(data::Database& db, QString imagesDirectory, QString fallbackFolder,
                             QObject* parent)
    : QObject(parent)
    , m_db(db)
    , m_imagesDirectory(std::move(imagesDirectory))
    , m_fallbackFolder(std::move(fallbackFolder))
{
    data::removeInterruptedRestore(m_fallbackFolder);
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
        const QString path = data::dailyBackupPath(folder, now.date());
        data::keepFullerBackup(m_db, path);
        data::writeBackup(m_db, m_imagesDirectory, path, now);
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

QVariantMap BackupManager::preview(const QUrl& file) const
{
    try {
        const data::BackupInfo info =
            data::inspectBackup(file.toLocalFile(), keyOf(file.toLocalFile()));
        return result(
            true, tr("Backup of %1 at %2: %3, %4.")
                          .arg(info.createdAt.toString(QStringLiteral("dd/MM/yyyy")),
                               info.createdAt.toString(QStringLiteral("HH:mm")),
                               tr("%Ln patient(s)", nullptr, info.patients),
                               tr("%Ln consultation(s)", nullptr, info.consultations)) +
                      QStringLiteral("\n\n") +
                      tr("The current data will be replaced. A copy of it is kept first, in the "
                         "backup folder."));
    } catch (const data::BackupError& e) {
        if (e.reason() == data::BackupError::Reason::Locked) {
            QVariantMap locked = result(false, refusal(e));
            locked.insert(QStringLiteral("locked"), true);
            return locked;
        }
        qWarning("Cannot restore the chosen file: %s", e.what());
        return result(false, refusal(e));
    }
}

bool BackupManager::unlock(const QUrl& file, const QString& secret)
{
    const auto lock = data::backupLock(file.toLocalFile());
    m_restoreKey = lock ? lock->unlockWithEither(secret) : std::nullopt;
    return m_restoreKey.has_value();
}

std::optional<data::EncryptionKey> BackupManager::keyOf(const QString& path) const
{
    const auto lock = data::backupLock(path);
    if (lock && m_db.encryption() && lock->isFor(m_db.encryption()->key)) {
        return m_db.encryption()->key;
    }
    return lock && m_restoreKey && lock->isFor(*m_restoreKey) ? m_restoreKey : std::nullopt;
}

QString BackupManager::backUpBeforeRestore(const QDateTime& now)
{
    const QString name = QStringLiteral("Sauvegarde avant restauration %1")
                             .arg(now.toString(QStringLiteral("yyyy-MM-dd HH-mm")));
    for (const QString& folder : {m_settings.folder(), m_fallbackFolder}) {
        // Never over an earlier copy: it may be the very file being restored.
        QString path = QDir(folder).filePath(name + QStringLiteral(".notamed"));
        for (int n = 2; QFile::exists(path); ++n) {
            path = QDir(folder).filePath(QStringLiteral("%1 (%2).notamed").arg(name).arg(n));
        }
        try {
            data::writeBackup(m_db, m_imagesDirectory, path, now);
            return path;
        } catch (const data::BackupError& e) {
            qWarning("Cannot copy the data to %s: %s", qPrintable(path), e.what());
        }
    }
    return {};
}

QVariantMap BackupManager::restore(const QUrl& file)
{
    const QString path = file.toLocalFile();
    const std::optional<data::EncryptionKey> key = keyOf(path);
    try {
        const data::BackupInfo info = data::inspectBackup(path, key); // refused before any copy
        const QString copy = backUpBeforeRestore(m_clock());
        if (copy.isEmpty()) {
            return result(false, tr("The current data could not be copied first, so nothing "
                                    "was restored."));
        }
        QDir().mkpath(m_fallbackFolder); // where the backup is prepared
        data::restoreBackup(m_db, path, m_imagesDirectory, m_fallbackFolder, key);
        m_restoreKey.reset();
        emit restored();
        return result(true, tr("The backup of %1 at %2 was restored. The data from before is "
                               "in « %3 ».")
                                .arg(info.createdAt.toString(QStringLiteral("dd/MM/yyyy")),
                                     info.createdAt.toString(QStringLiteral("HH:mm")),
                                     QFileInfo(copy).completeBaseName()));
    } catch (const data::BackupError& e) {
        qWarning("Cannot restore the chosen file: %s", e.what());
        return result(false, refusal(e));
    }
}

} // namespace notamed::app

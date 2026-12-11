#pragma once

#include "BackupSettings.h"

#include <QDateTime>
#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

#include <functional>

namespace cabinet::data {
class Database;
}

namespace cabinet::app {

// Makes the daily backups (see data/Backups.h): today's file in the folder chosen in
// BackupSettings, then the older ones pruned as the settings say. When that folder cannot
// be reached (the USB stick is unplugged), the backup goes to `fallbackFolder` on this
// computer instead, and the next one tries the chosen folder again.
class BackupManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Use AppServices.backups")

    // The last backup that reached the chosen folder; invalid if none yet.
    Q_PROPERTY(QDateTime lastBackup READ lastBackup NOTIFY statusChanged FINAL)
    // "Last backup: today at 09:12.", or that there is none yet.
    Q_PROPERTY(QString lastBackupText READ lastBackupText NOTIFY statusChanged FINAL)
    // No backup has reached the chosen folder for kOverdueDays (counted from the first
    // start when there was never one), and the sentence saying so.
    Q_PROPERTY(bool overdue READ overdue NOTIFY statusChanged FINAL)
    Q_PROPERTY(QString overdueText READ overdueText NOTIFY statusChanged FINAL)
    // Why the last backup did not reach the chosen folder; empty when it did.
    Q_PROPERTY(QString error READ error NOTIFY statusChanged FINAL)

public:
    static constexpr int kOverdueDays = 7;

    BackupManager(data::Database& db, QString imagesDirectory, QString fallbackFolder,
                  QObject* parent = nullptr);

    [[nodiscard]] QDateTime lastBackup() const;
    [[nodiscard]] QString lastBackupText() const;
    [[nodiscard]] bool overdue() const;
    [[nodiscard]] QString overdueText() const;
    [[nodiscard]] QString error() const { return m_error; }
    [[nodiscard]] QString fallbackFolder() const { return m_fallbackFolder; }

    // Today's backup, made now: it replaces an earlier one of today. True when it reached
    // the chosen folder.
    Q_INVOKABLE bool backUpNow();
    // At startup: today's backup, unless the chosen folder has it already.
    void backUpIfDue();

    // For tests: what "now" is.
    void setClock(std::function<QDateTime()> clock) { m_clock = std::move(clock); }

signals:
    void statusChanged();

private:
    // Since when backups are awaited: the last one in the chosen folder, else the first start.
    [[nodiscard]] QDateTime awaitedSince() const;
    // Writes today's backup into `folder` and prunes it. False when it could not.
    bool backUpTo(const QString& folder, const QDateTime& now);

    data::Database& m_db;
    QString m_imagesDirectory;
    QString m_fallbackFolder;
    BackupSettings m_settings;
    std::function<QDateTime()> m_clock = [] { return QDateTime::currentDateTime(); };
    QString m_error;
};

} // namespace cabinet::app

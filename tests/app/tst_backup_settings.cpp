#include "TestEnvironment.h"
#include "controllers/BackupSettings.h"

#include <QDir>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

#include <memory>

using cabinet::app::BackupSettings;

class TestBackupSettings : public QObject
{
    Q_OBJECT

    std::unique_ptr<TestEnvironment> m_env;

private slots:
    void init() { m_env = std::make_unique<TestEnvironment>(); }
    void cleanup() { m_env.reset(); }

    void defaultsToDocumentsCabinet()
    {
        QCOMPARE(BackupSettings::defaultFolder(),
                 QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
                     .filePath(QStringLiteral("Cabinet")));
        QSettings().remove(QStringLiteral("backup/folder"));
        BackupSettings settings;
        QCOMPARE(settings.folder(), BackupSettings::defaultFolder());
        QCOMPARE(settings.daily(), 30);
        QCOMPARE(settings.months(), 12);
    }

    void remembersTheFolderChosen()
    {
        BackupSettings settings;
        QSignalSpy changed(&settings, &BackupSettings::folderChanged);
        const QString stick = m_env->filesDir.filePath(QStringLiteral("stick"));

        settings.chooseFolder(QUrl::fromLocalFile(stick));
        QCOMPARE(settings.folder(), stick);
        QCOMPARE(settings.folderUrl(), QUrl::fromLocalFile(stick));
        QCOMPARE(changed.count(), 1);
        settings.chooseFolder(QUrl::fromLocalFile(stick)); // the same again: nothing changes
        settings.chooseFolder(QUrl());                     // the dialog gave nothing
        QCOMPARE(changed.count(), 1);
        QCOMPARE(BackupSettings().folder(), stick); // saved for every instance
    }

    void remembersTheRetention()
    {
        BackupSettings settings;
        QSignalSpy changed(&settings, &BackupSettings::retentionChanged);
        settings.setDaily(7);
        settings.setMonths(3);
        QCOMPARE(changed.count(), 2);
        settings.setDaily(7); // unchanged
        QCOMPARE(changed.count(), 2);

        const BackupSettings other;
        QCOMPARE(other.daily(), 7);
        QCOMPARE(other.months(), 3);
        QCOMPARE(other.retention().daily, 7);
        QCOMPARE(other.retention().months, 3);
    }

    void keepsTheRetentionInRange()
    {
        BackupSettings settings;
        settings.setDaily(0); // the newest backup is always kept
        QCOMPARE(settings.daily(), 1);
        settings.setDaily(10000);
        QCOMPARE(settings.daily(), BackupSettings::kMaxDaily);
        settings.setMonths(-1);
        QCOMPARE(settings.months(), 0);
        settings.setMonths(10000);
        QCOMPARE(settings.months(), BackupSettings::kMaxMonths);
    }
};

QTEST_GUILESS_MAIN(TestBackupSettings)
#include "tst_backup_settings.moc"

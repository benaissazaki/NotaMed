#include "SingleInstance.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QThread>

#include <memory>

using cabinet::app::SingleInstance;

class TestSingleInstance : public QObject
{
    Q_OBJECT

private slots:
    void tellsTheRunningCopy()
    {
        const QTemporaryDir dir;
        SingleInstance first(dir.path());
        QVERIFY(first.start());
        QSignalSpy startedAgain(&first, &SingleInstance::startedAgain);

        for (int times = 1; times <= 2; ++times) {
            SingleInstance second(dir.path());
            QVERIFY(!second.start());
            QTRY_COMPARE(startedAgain.count(), times);
        }
    }

    void runsOncePerDataFolder()
    {
        const QTemporaryDir dir;
        const QTemporaryDir otherUser;
        SingleInstance first(dir.path());
        SingleInstance other(otherUser.path());
        QVERIFY(first.start());
        QVERIFY(other.start());
    }

    void waitsForTheRunningCopyToClose()
    {
        const QTemporaryDir dir;
        auto first = std::make_unique<SingleInstance>(dir.path());
        QVERIFY(first->start());
        first->stop(); // closing: making its backup

        // Gone half a second later.
        std::unique_ptr<QThread> closing(QThread::create([&first] {
            QThread::msleep(500);
            first.reset();
        }));
        first->moveToThread(closing.get());
        closing->start();
        SingleInstance second(dir.path());
        QVERIFY(second.start());
        QVERIFY(closing->wait());
    }

    void opensWithoutALockFile()
    {
        const QTemporaryDir dir;
        QFile blocker(dir.filePath(QStringLiteral("blocker")));
        QVERIFY(blocker.open(QIODevice::WriteOnly));
        SingleInstance first(dir.filePath(QStringLiteral("blocker/folder"))); // cannot exist
        QVERIFY(first.start());
    }

    void createsTheDataFolder()
    {
        const QTemporaryDir dir;
        SingleInstance first(dir.filePath(QStringLiteral("new/folder")));
        QVERIFY(first.start());
        QVERIFY(QFile::exists(dir.filePath(QStringLiteral("new/folder/cabinet.lock"))));
    }
};

QTEST_GUILESS_MAIN(TestSingleInstance)
#include "tst_single_instance.moc"

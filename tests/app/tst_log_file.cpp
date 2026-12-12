#include "LogFile.h"

#include <QFile>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTest>

using notamed::app::LogFile;

class TestLogFile : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;

    [[nodiscard]] QString path() const
    {
        return m_dir.filePath(QString::fromLatin1(QTest::currentTestFunction()));
    }

    static QString read(const QString& path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    }

private slots:
    void keepsWhatIsReported()
    {
        {
            const LogFile log(path());
            qInfo("Started");
            qWarning("Cannot save %s", "Bénali");
        }
        qInfo("Not while there is no log");
        {
            const LogFile log(path()); // the next start adds to it
            qCritical("Cannot open");
        }
        static const QRegularExpression expected(
            QStringLiteral(R"(^\d{4}-\d\d-\d\dT\d\d:\d\d:\d\d info: Started
\S+ warning: Cannot save Bénali
\S+ error: Cannot open
$)"));
        QVERIFY2(expected.match(read(path())).hasMatch(), qPrintable(read(path())));
    }

    void givesTheLastLines()
    {
        QCOMPARE(LogFile::lastLines(path(), 2), QStringList());
        const LogFile log(path());
        for (const char* message : {"one", "two", "three"}) {
            qInfo("%s", message);
        }
        const QStringList last = LogFile::lastLines(path(), 2);
        QCOMPARE(last.size(), 2);
        QVERIFY(last.at(0).endsWith(QStringLiteral("two")));
        QVERIFY(last.at(1).endsWith(QStringLiteral("three")));
        QCOMPARE(LogFile::lastLines(path(), 10).size(), 3);
    }

    void staysSmall()
    {
        for (const char* content : {"older", "old"}) {
            QFile full(path());
            QVERIFY(full.open(QIODevice::WriteOnly));
            full.write(content);
            QVERIFY(full.resize(LogFile::kMaxSize));
            full.close();

            const LogFile log(path());
            qInfo("New");
            QVERIFY(read(path()).endsWith(QStringLiteral("info: New\n")));
            QVERIFY(QFile(path()).size() < 100);
            const QString old = read(path() + QStringLiteral(".old"));
            QCOMPARE(old.size(), LogFile::kMaxSize);
            QVERIFY(old.startsWith(QString::fromLatin1(content)));
        }
    }

    void worksWithoutItsFile()
    {
        const LogFile log(m_dir.filePath(QStringLiteral("missing/folder/notamed.log")));
        qInfo("Nowhere to go");
    }
};

QTEST_GUILESS_MAIN(TestLogFile)
#include "tst_log_file.moc"

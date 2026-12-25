#include "LogFile.h"
#include "PatientFormController.h"
#include "PracticeController.h"
#include "SupportReport.h"
#include "TestEnvironment.h"

#include <QDir>
#include <QFile>
#include <QImage>
#include <QTest>

#include <memory>

using notamed::app::LogFile;
using notamed::app::SupportReport;

class TestSupportReport : public QObject
{
    Q_OBJECT

    std::unique_ptr<TestEnvironment> m_env;

    notamed::core::Patient addPatient()
    {
        notamed::core::Patient p;
        p.lastName = QStringLiteral("Zerrouki");
        p.firstName = QStringLiteral("Yasmina");
        p.phone = QStringLiteral("0555123456");
        p.address = QStringLiteral("Rue Didouche");
        p.insertionDate = QDate::currentDate();
        return m_env->services->patients().create(p);
    }

private slots:
    void init() { m_env = std::make_unique<TestEnvironment>(); }
    void cleanup() { m_env.reset(); }

    void describesNotaMed()
    {
        addPatient();
        QCoreApplication::setApplicationVersion(QStringLiteral("1.2.3"));
        QVERIFY(m_env->services->backups()->backUpNow());
        {
            const LogFile log(LogFile::pathIn(m_env->filesDir.path()));
            qWarning("Something failed");
        }
        const QString text = SupportReport::text();
        for (const char* line : {"Version: 1.2.3\n", "Database: intact, version 12\n",
                                 "Patients: 1\n", "Consultations: 0\n", "Daily backups there: 1\n",
                                 "Last backup: today at", "warning: Something failed\n"}) {
            QVERIFY2(text.contains(QString::fromLatin1(line)), qPrintable(text));
        }
        QVERIFY(!text.contains(QStringLiteral("Memory: 0")));
    }

    void saysWhenTheBackupFolderIsMissing()
    {
        QVERIFY(m_env->backupDir.remove());
        QVERIFY(SupportReport::text().contains(QStringLiteral("This folder cannot be found.")));
    }

    // What fails with a patient open, or a file named after one, must not name them.
    void saysNothingAboutPatients()
    {
        const notamed::core::Patient patient = addPatient();
        QTemporaryDir dir;
        const auto named = [&dir](const char* suffix) {
            return dir.filePath(QStringLiteral("Zerrouki Yasmina.") + QString::fromLatin1(suffix));
        };
        {
            const LogFile log(LogFile::pathIn(m_env->filesDir.path()));
            auto* services = m_env->services.get();

            // Restoring a file that is not a backup, then one that is missing.
            QFile notABackup(named("notamed"));
            QVERIFY(notABackup.open(QIODevice::WriteOnly));
            notABackup.write("Zerrouki");
            notABackup.close();
            for (const char* suffix : {"notamed", "missing"}) {
                const QUrl file = QUrl::fromLocalFile(named(suffix));
                (void)services->backups()->preview(file);
                (void)services->backups()->restore(file);
            }
            // A logo that cannot be used.
            QVERIFY(QImage(8, 8, QImage::Format_RGB32).save(named("bmp")));
            notamed::app::PracticeController practice;
            QVERIFY(!practice.chooseLogo(QUrl::fromLocalFile(named("bmp"))));
            for (const char* suffix : {"missing", "bmp"}) {
                try {
                    (void)services->images().add(named(suffix));
                } catch (const notamed::data::FileStoreError& e) {
                    qWarning("Cannot copy the logo: %s", e.what());
                }
            }
            // A patient that can be read but not saved.
            m_env->db->connection().exec("PRAGMA query_only = ON");
            notamed::app::PatientFormController form;
            form.load(patient.id.toString(QUuid::WithoutBraces));
            form.setProperty("phone", QStringLiteral("0666123456"));
            QVERIFY(!form.save());
            m_env->db->connection().exec("PRAGMA query_only = OFF");
        }
        const QString text = SupportReport::text();
        QVERIFY2(text.count(QStringLiteral("warning: ")) >= 7, qPrintable(text)); // all were logged
        for (const char* secret : {"Zerrouki", "Yasmina", "0555", "0666", "Didouche"}) {
            QVERIFY2(!text.contains(QString::fromLatin1(secret), Qt::CaseInsensitive),
                     qPrintable(text));
        }
    }

    void hidesTheUserName()
    {
        {
            const LogFile log(LogFile::pathIn(m_env->filesDir.path()));
            qWarning("Cannot write %s", qPrintable(QDir::home().filePath("Documents/NotaMed")));
        }
        const QString text = SupportReport::text();
        QVERIFY(text.contains(QStringLiteral("Cannot write ~/Documents/NotaMed")));
        QVERIFY(!text.contains(QDir::homePath()));
    }

    void writesAFile()
    {
        QTemporaryDir desktop;
        SupportReport report;
        QVERIFY(report.createIn(desktop.path()));
        QVERIFY(report.fileName().startsWith(QStringLiteral("Rapport NotaMed 20")));
        QFile file(report.file().toLocalFile());
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(file.readAll().contains("NotaMed report"));

        QVERIFY(!report.createIn(desktop.filePath(QStringLiteral("missing"))));
        QVERIFY(report.fileName().isEmpty());
        QVERIFY(!report.error().isEmpty());
    }

    void worksWithoutTheDatabase()
    {
        notamed::app::AppServices::setInstance(nullptr);
        const QString text = SupportReport::text();
        QVERIFY(text.contains(QStringLiteral("Database: cannot be opened")));
        QVERIFY(text.contains(QStringLiteral("Printers: ")) ||
                text.contains(QStringLiteral("Prescriptions: ")));
    }
};

QTEST_MAIN(TestSupportReport)
#include "tst_support_report.moc"

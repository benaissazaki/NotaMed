#include "ConsultationFormController.h"
#include "PracticeController.h"
#include "PrescriptionPrinter.h"
#include "TestEnvironment.h"

#include <QDir>
#include <QFile>
#include <QImage>
#include <QPdfDocument>
#include <QPrinter>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <SQLiteCpp/Database.h>
#include <memory>

using namespace notamed::app;

class TestPrescriptionPrinter : public QObject
{
    Q_OBJECT

    std::unique_ptr<TestEnvironment> m_env;
    QString m_consultationId;

private slots:
    void init()
    {
        m_env = std::make_unique<TestEnvironment>();
        notamed::core::Patient p;
        p.lastName = QStringLiteral("Benali");
        p.firstName = QStringLiteral("Fatima");
        p.birthDate = QDate(1950, 3, 12);
        p.insertionDate = QDate(2024, 1, 15);
        const QString patientId = m_env->services->patients().create(p).id.toString();

        ConsultationFormController form;
        form.startNew(patientId);
        form.setProperty("date", QStringLiteral("10/12/2026"));
        form.setMedicationName(0, QStringLiteral("Doliprane 1000 mg"));
        form.setQuantity(0, QStringLiteral("1 comprimé le soir"));
        QVERIFY(form.save());
        m_consultationId = form.consultationId();
    }

    void cleanup() { m_env.reset(); }

    void savesThePracticeOnItsOwn()
    {
        {
            PracticeController practice;
            QVERIFY(practice.doctorName().isEmpty());
            practice.setDoctorName(QStringLiteral("Dr Karim Haddad"));
            practice.setPreprintedPaper(true);
            // Saved shortly after the last change...
            QTRY_COMPARE(m_env->services->practice().get().doctorName,
                         QStringLiteral("Dr Karim Haddad"));
            QVERIFY(m_env->services->practice().get().preprintedPaper);
            // ... or when leaving, whichever comes first.
            practice.setPhone(QStringLiteral("023 45 67 89"));
        }
        QCOMPARE(m_env->services->practice().get().phone, QStringLiteral("023 45 67 89"));
        PracticeController again;
        QCOMPARE(again.doctorName(), QStringLiteral("Dr Karim Haddad"));
        QVERIFY(again.error().isEmpty());
    }

    void choosesReplacesAndRemovesTheLogo()
    {
        QTemporaryDir dir;
        QImage image(120, 60, QImage::Format_RGB32);
        image.fill(Qt::darkBlue);
        const QString first = dir.filePath(QStringLiteral("logo.png"));
        const QString second = dir.filePath(QStringLiteral("other.jpg"));
        QVERIFY(image.save(first));
        QVERIFY(image.save(second));

        PracticeController practice;
        QVERIFY(practice.logo().isEmpty());
        QVERIFY(practice.chooseLogo(QUrl::fromLocalFile(first)));
        const QString copy = practice.logo().toLocalFile();
        QVERIFY(QFile::exists(copy)); // a copy of its own...
        QVERIFY(copy != first);
        QVERIFY(!m_env->services->practice().get().logoFile.isEmpty()); // ... saved at once

        QVERIFY(practice.chooseLogo(QUrl::fromLocalFile(second)));
        QVERIFY(QFile::exists(practice.logo().toLocalFile()));
        QVERIFY(!QFile::exists(copy)); // the one it replaces is gone

        const QString last = practice.logo().toLocalFile();
        practice.removeLogo();
        QVERIFY(practice.logo().isEmpty());
        QVERIFY(!QFile::exists(last));
        QVERIFY(m_env->services->practice().get().logoFile.isEmpty());
        QVERIFY(QFile::exists(first)); // the user's own file is never touched
    }

    void refusesWhatIsNotALogo()
    {
        QTemporaryDir dir;
        const QString notAnImage = dir.filePath(QStringLiteral("logo.png"));
        QFile file(notAnImage);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("not an image");
        file.close();
        QImage gif(40, 40, QImage::Format_RGB32);
        gif.fill(Qt::red);
        const QString bmp = dir.filePath(QStringLiteral("logo.bmp"));
        QVERIFY(gif.save(bmp));

        PracticeController practice;
        QVERIFY(!practice.chooseLogo(QUrl::fromLocalFile(notAnImage)));
        QVERIFY(!practice.logoError().isEmpty());
        QVERIFY(!practice.chooseLogo(QUrl::fromLocalFile(bmp)));
        QVERIFY(!practice.logoError().isEmpty());
        QVERIFY(practice.logo().isEmpty());
        QVERIFY(QDir(m_env->services->images().directory()).isEmpty());
    }

    // Details that could not be read are never saved over with blanks.
    void neverSavesOverUnreadDetails()
    {
        notamed::core::Practice stored;
        stored.doctorName = QStringLiteral("Dr Karim Haddad");
        m_env->services->practice().save(stored);

        m_env->db->connection().exec("ALTER TABLE practice RENAME TO practice_hidden");
        PracticeController practice;
        QVERIFY(!practice.error().isEmpty());
        m_env->db->connection().exec("ALTER TABLE practice_hidden RENAME TO practice");
        practice.setPhone(QStringLiteral("023 45 67 89"));
        QVERIFY(!practice.save());
        QCOMPARE(m_env->services->practice().get(), stored);
    }

    void previewsAndPrints()
    {
        PrescriptionPrinter printer;
        printer.setConsultationId(m_consultationId);
        QCOMPARE(printer.pages().size(), 1);
        const QString page = printer.pages().constFirst().toLocalFile();
        QVERIFY(QFile::exists(page));
        QVERIFY(printer.letterheadMissing()); // nothing in Settings yet

        QTemporaryDir dir;
        QPrinter pdf(QPrinter::HighResolution);
        pdf.setOutputFormat(QPrinter::PdfFormat);
        pdf.setOutputFileName(dir.filePath(QStringLiteral("out.pdf")));
        QVERIFY(printer.printOn(pdf));
        QVERIFY(printer.error().isEmpty());

        QPdfDocument document;
        QCOMPARE(document.load(pdf.outputFileName()), QPdfDocument::Error::None);
        QCOMPARE(document.pageCount(), 1);
        QCOMPARE(document.pagePointSize(0).toSize(), QSize(420, 595)); // A5
        const QString text = document.getAllText(0).text().simplified();
        QVERIFY(text.contains(QStringLiteral("BENALI Fatima")));
        QVERIFY(text.contains(QStringLiteral("76"))); // her age that day
        QVERIFY(text.contains(QStringLiteral("10/12/2026")));
        QVERIFY(text.contains(QStringLiteral("1. Doliprane 1000 mg")));
        QVERIFY(text.contains(QStringLiteral("1 comprimé le soir")));

        // A new preview replaces the old one: the practice's details now appear.
        PracticeController practice;
        practice.setDoctorName(QStringLiteral("Dr Karim Haddad"));
        QVERIFY(practice.save());
        printer.setConsultationId(m_consultationId);
        QVERIFY(!printer.letterheadMissing());
        QVERIFY(!QFile::exists(page));
        const QString newPage = printer.pages().constFirst().toLocalFile();
        QVERIFY(QFile::exists(newPage));

        // Previews hold patients' details: they go when the printer does.
        {
            PrescriptionPrinter gone;
        }
        QVERIFY(QFile::exists(newPage));
        printer.setConsultationId({});
        QVERIFY(!QFile::exists(newPage));
    }

    void printsOnThePaperChosen()
    {
        {
            PrescriptionPrinter printer;
            QCOMPARE(printer.paper(), QStringLiteral("A5")); // the default
            printer.setConsultationId(m_consultationId);
            const QUrl a5 = printer.pages().constFirst();
            QSignalSpy pagesChanged(&printer, &PrescriptionPrinter::pagesChanged);
            printer.setPaper(QStringLiteral("A4"));
            QCOMPARE(pagesChanged.count(), 1); // the preview follows
            QVERIFY(printer.pages().constFirst() != a5);

            QTemporaryDir dir;
            QPrinter pdf(QPrinter::HighResolution);
            pdf.setOutputFormat(QPrinter::PdfFormat);
            pdf.setOutputFileName(dir.filePath(QStringLiteral("out.pdf")));
            QVERIFY(printer.printOn(pdf));
            QPdfDocument document;
            QCOMPARE(document.load(pdf.outputFileName()), QPdfDocument::Error::None);
            QCOMPARE(document.pagePointSize(0).toSize(), QSize(595, 842));
        }
        PrescriptionPrinter again; // remembered
        QCOMPARE(again.paper(), QStringLiteral("A4"));
        again.setPaper(QStringLiteral("A5"));
    }

    // One page at a time, to turn the sheet over; the last one can be printed again.
    void printsEachSideOnItsOwn()
    {
        auto consultation =
            *m_env->services->consultations().findById(QUuid::fromString(m_consultationId));
        const auto line = consultation.lines.front();
        for (int i = 0; i < 13; ++i) {
            consultation.lines.push_back(line);
        }
        m_env->services->consultations().update(consultation);

        PrescriptionPrinter printer;
        printer.setConsultationId(m_consultationId);
        QCOMPARE(printer.pages().size(), 2);
        QTemporaryDir dir;
        const auto print = [&printer, &dir](const QString& name) {
            QPrinter pdf(QPrinter::HighResolution);
            pdf.setOutputFormat(QPrinter::PdfFormat);
            pdf.setOutputFileName(dir.filePath(name));
            QPdfDocument document;
            if (!printer.printOn(pdf) ||
                document.load(pdf.outputFileName()) != QPdfDocument::Error::None ||
                document.pageCount() != 1) {
                return QString();
            }
            return document.getAllText(0).text().simplified();
        };
        QCOMPARE(printer.nextPage(), 1);
        QVERIFY(print(QStringLiteral("1.pdf")).contains(QStringLiteral("1. Doliprane")));
        QCOMPARE(printer.nextPage(), 2);
        printer.goBack();
        QVERIFY(print(QStringLiteral("again.pdf")).contains(QStringLiteral("1. Doliprane")));
        QVERIFY(print(QStringLiteral("2.pdf")).contains(QStringLiteral("14. Doliprane")));
        QCOMPARE(printer.nextPage(), 3);
        QVERIFY(print(QStringLiteral("3.pdf")).isEmpty()); // no such page

        printer.setConsultationId(m_consultationId);
        QCOMPARE(printer.nextPage(), 1);
    }

    void refusesAnUnknownConsultation()
    {
        PrescriptionPrinter printer;
        printer.setConsultationId(QUuid::createUuidV7().toString());
        QVERIFY(printer.pages().isEmpty());
        QTemporaryDir dir;
        QPrinter pdf;
        pdf.setOutputFormat(QPrinter::PdfFormat);
        pdf.setOutputFileName(dir.filePath(QStringLiteral("out.pdf")));
        QVERIFY(!printer.printOn(pdf));
        QVERIFY(!printer.error().isEmpty());
    }

    void remembersThePrinter()
    {
        {
            PrescriptionPrinter printer;
            printer.setPrinterName(QStringLiteral("Bureau"));
        }
        // Remembered only while it is still installed: else the system's default.
        PrescriptionPrinter printer;
        QCOMPARE(printer.printerName() == QStringLiteral("Bureau"),
                 printer.printers().contains(QStringLiteral("Bureau")));
    }
};

QTEST_MAIN(TestPrescriptionPrinter)
#include "tst_prescription_printer.moc"

#include "print/Prescription.h"

#include <QPainter>
#include <QPdfDocument>
#include <QTemporaryDir>
#include <QTest>

using namespace notamed;

namespace {

print::PrescriptionData sample(int lines)
{
    print::PrescriptionData data;
    data.practice.doctorName = QStringLiteral("Dr Karim Haddad");
    data.practice.specialty = QStringLiteral("Médecine générale");
    data.practice.orderNumber = QStringLiteral("16/4521");
    data.practice.address = QStringLiteral("12 rue Didouche Mourad\n16000 Alger");
    data.practice.phone = QStringLiteral("023 45 67 89");
    data.patientName = QStringLiteral("BENALI Fatima");
    data.patientAge = 76;
    data.date = QDate(2026, 12, 10);
    const QStringList names{QStringLiteral("Doliprane 1000 mg"), QStringLiteral("Smecta"),
                            QStringLiteral("Spasfon Lyoc 80 mg")};
    for (int i = 0; i < lines; ++i) {
        data.lines.push_back(
            {.medicationId = {},
             .medicationName = names.at(i % names.size()),
             .quantity = QStringLiteral("1 comprimé matin et soir pendant 5 jours"),
             .duration = QStringLiteral("7 jours")});
    }
    return data;
}

// A wide logo: a dark frame with a dark bar across it.
QImage logo()
{
    QImage image(400, 200, QImage::Format_RGB32);
    image.fill(Qt::white);
    QPainter painter(&image);
    painter.fillRect(0, 0, 400, 200, Qt::darkBlue);
    painter.fillRect(20, 20, 360, 160, Qt::white);
    painter.fillRect(20, 90, 360, 20, Qt::darkBlue);
    return image;
}

// Whether the top right corner of the page (where the logo goes) has any ink.
bool inkTopRight(const QImage& page)
{
    const int width = page.width();
    for (int y = 0; y < page.height() / 6; ++y) {
        for (int x = width * 3 / 4; x < width; ++x) {
            if (page.pixelColor(x, y).lightness() < 200) {
                return true;
            }
        }
    }
    return false;
}

// The PDF's text with spaces simplified, and its page count.
QString pdfText(const QString& path, int* pages)
{
    QPdfDocument pdf;
    if (pdf.load(path) != QPdfDocument::Error::None) {
        return {};
    }
    *pages = pdf.pageCount();
    QString text;
    for (int page = 0; page < pdf.pageCount(); ++page) {
        text += pdf.getAllText(page).text() + u'\n';
    }
    return text.simplified();
}

} // namespace

class TestPrescription : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;

    QString write(const print::PrescriptionData& data, int* pages)
    {
        const QString path = m_dir.filePath(QStringLiteral("prescription.pdf"));
        if (!print::writePdf(path, QStringLiteral("Ordonnance"), print::prescription(data),
                             data.pageSize)) {
            return {};
        }
        // Saved for a look at the page: NOTAMED_SCREENSHOT_DIR=… tst_prescription
        const QString shots = qEnvironmentVariable("NOTAMED_SCREENSHOT_DIR");
        if (!shots.isEmpty()) {
            const auto images = print::renderPages(print::prescription(data), 110, data.pageSize);
            for (int i = 0; i < images.size(); ++i) {
                images.at(i).save(QStringLiteral("%1/prescription-%2-%3-%4.png")
                                      .arg(shots, QTest::currentTestFunction())
                                      .arg(data.lines.size())
                                      .arg(i + 1));
            }
        }
        return pdfText(path, pages);
    }

private slots:
    void leavesOutTheDateAndTitleWhenTurnedOff()
    {
        print::PrescriptionData data = sample(1);
        data.practice.printDate = false;
        data.practice.printTitle = false;
        int pages = 0;
        const QString text = write(data, &pages);
        QVERIFY(text.contains(QStringLiteral("BENALI Fatima")));
        QVERIFY(!text.contains(QStringLiteral("10/12/2026")));
        QVERIFY(!text.contains(QStringLiteral("PRESCRIPTION")));
    }

    // Everything takes the color, front and back: no black is left.
    void printsInTheChosenColor()
    {
        print::PrescriptionData data = sample(14);
        data.practice.textColor = QStringLiteral("#c00000");
        int pages = 0;
        write(data, &pages);
        const auto images = print::renderPages(print::prescription(data), 110, data.pageSize);
        QCOMPARE(images.size(), 2);
        for (const QImage& image : images) {
            bool red = false;
            for (int y = 0; y < image.height(); ++y) {
                for (int x = 0; x < image.width(); ++x) {
                    const QColor pixel = image.pixelColor(x, y);
                    QVERIFY(pixel.red() >= 0xB0);
                    red = red || pixel.green() < 0x40;
                }
            }
            QVERIFY(red);
        }
    }

    void printsTheDurationWithALongName()
    {
        print::PrescriptionData data = sample(1);
        data.lines[0].medicationName = QStringLiteral(
            "AMOXICILLINE ACIDE CLAVULANIQUE 1G/125MG POUDRE POUR SUSPENSION BUVABLE EN SACHET");
        data.lines[0].duration = QStringLiteral("10 jours");
        int pages = 0;
        const QString text = write(data, &pages);
        QCOMPARE(pages, 1);
        QVERIFY(text.contains(QStringLiteral("10 jours")));
        QVERIFY(text.contains(QStringLiteral("SACHET")));
    }

    void printsLetterheadPatientAndMedications()
    {
        int pages = 0;
        const QString text = write(sample(3), &pages);
        QCOMPARE(pages, 1);
        for (const char* expected :
             {"Dr Karim Haddad", "16/4521", "Médecine générale", "12 rue Didouche Mourad",
              "023 45 67 89", "10/12/2026", "BENALI Fatima", "76", "1. Doliprane 1000 mg",
              "2. Smecta", "3. Spasfon Lyoc 80 mg", "1 comprimé matin et soir pendant 5 jours"}) {
            QVERIFY2(text.contains(QString::fromUtf8(expected)), expected);
        }
        QVERIFY(!text.contains(QStringLiteral("Page 1")));
    }

    void leavesTheLetterheadToPreprintedPaper()
    {
        print::PrescriptionData data = sample(2);
        data.practice.preprintedPaper = true;
        int pages = 0;
        const QString text = write(data, &pages);
        QVERIFY(!text.contains(QStringLiteral("Karim")));
        QVERIFY(text.contains(QStringLiteral("BENALI Fatima")));
        QVERIFY(text.contains(QStringLiteral("2. Smecta")));
    }

    void continuesOnMorePages()
    {
        int pages = 0;
        const QString text = write(sample(14), &pages);
        QCOMPARE(pages, 2);
        QVERIFY(text.contains(QStringLiteral("14. Smecta")));
        QVERIFY(!text.contains(QStringLiteral("Page")));
        QCOMPARE(text.count(QStringLiteral("BENALI Fatima")), 1); // not on the back
        QCOMPARE(text.count(QStringLiteral("Dr Karim Haddad")), 1);
    }

    // Pre-printed paper: nothing over its header and footer, but its back is blank.
    void leavesTheHeaderAndFooterOfPreprintedPaper()
    {
        print::PrescriptionData data = sample(14);
        data.practice.preprintedPaper = true;
        data.practice.headerSpaceMm = 45;
        data.practice.footerSpaceMm = 35;
        int pages = 0;
        const QString text = write(data, &pages);
        QCOMPARE(pages, 2);
        QVERIFY(text.contains(QStringLiteral("14. Smecta")));

        const auto images = print::renderPages(print::prescription(data), 254, data.pageSize);
        const auto inked = [&images](int page, int fromMm, int toMm) {
            const QImage& image = images.at(page);
            for (int y = fromMm * 10; y < std::min(toMm * 10, image.height()); ++y) {
                for (int x = 0; x < image.width(); ++x) {
                    if (image.pixelColor(x, y).lightness() < 200) {
                        return true;
                    }
                }
            }
            return false;
        };
        QVERIFY(!inked(0, 0, 45));
        QVERIFY(!inked(0, 175, 210));
        QVERIFY(inked(0, 150, 175)); // but right down to the footer
        QVERIFY(inked(1, 0, 45));
    }

    void printsOnA4Too()
    {
        print::PrescriptionData data = sample(14);
        data.pageSize = QPageSize::A4;
        int pages = 0;
        const QString text = write(data, &pages);
        QCOMPARE(pages, 1); // 14 medications fit on A4
        QVERIFY(text.contains(QStringLiteral("14. Smecta")));
        QVERIFY(text.contains(QStringLiteral("Dr Karim Haddad")));

        QPdfDocument pdf;
        QCOMPARE(pdf.load(m_dir.filePath(QStringLiteral("prescription.pdf"))),
                 QPdfDocument::Error::None);
        QCOMPARE(pdf.pagePointSize(0).toSize(), QSize(595, 842));
    }

    void printsTheLogoAtTheTopRight()
    {
        print::PrescriptionData data = sample(2);
        const auto plain = print::renderPages(print::prescription(data), 72, data.pageSize);
        QVERIFY(!inkTopRight(plain.constFirst()));

        data.logo = logo();
        int pages = 0;
        const QString text = write(data, &pages); // the letterhead still all there
        QVERIFY(text.contains(QStringLiteral("Dr Karim Haddad")));
        QVERIFY(text.contains(QStringLiteral("12 rue Didouche Mourad")));
        const auto withLogo = print::renderPages(print::prescription(data), 72, data.pageSize);
        QVERIFY(inkTopRight(withLogo.constFirst()));

        // Pre-printed paper carries its own.
        data.practice.preprintedPaper = true;
        const auto preprinted = print::renderPages(print::prescription(data), 72, data.pageSize);
        QVERIFY(!inkTopRight(preprinted.constFirst()));
    }

    // Some printers' dots are not square (here twice as many across as down): the margins
    // still measure 14 mm on the paper.
    void keepsItsShapeOnNonSquareDots()
    {
        constexpr qreal dpiDown = 100;
        constexpr qreal dpiAcross = 200;
        constexpr qreal millimetresPerInch = 25.4;
        QImage page(qRound(148 * dpiAcross / millimetresPerInch),
                    qRound(210 * dpiDown / millimetresPerInch), QImage::Format_RGB32);
        page.setDotsPerMeterX(qRound(dpiAcross / millimetresPerInch * 1000));
        page.setDotsPerMeterY(qRound(dpiDown / millimetresPerInch * 1000));
        page.fill(Qt::white);
        const auto layout = print::prescription(sample(1))(page);
        QPainter painter(&page);
        layout->paintPage(painter, 0);
        painter.end();

        int left = page.width();
        int right = 0;
        for (int y = 0; y < page.height(); ++y) {
            for (int x = 0; x < page.width(); ++x) {
                if (page.pixelColor(x, y).lightness() < 128) {
                    left = std::min(left, x);
                    right = std::max(right, x);
                }
            }
        }
        const qreal margin = 14 * dpiAcross / millimetresPerInch; // 110 dots
        QVERIFY2(qAbs(left - margin) < 4, qPrintable(QString::number(left)));
        QVERIFY2(qAbs(page.width() - 1 - right - margin) < 4, qPrintable(QString::number(right)));
    }

    void leavesOutWhatIsUnknown()
    {
        print::PrescriptionData data = sample(1);
        data.practice = {};
        data.patientAge = -1;
        int pages = 0;
        const QString text = write(data, &pages);
        QVERIFY(text.contains(QStringLiteral("BENALI Fatima")));
        QVERIFY(!text.contains(QStringLiteral("year")));
        QVERIFY(!text.contains(QStringLiteral("Tel.")));
    }
};

QTEST_MAIN(TestPrescription)
#include "tst_prescription.moc"

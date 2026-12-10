#include "print/PdfExport.h"

#include <QPdfDocument>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTest>

using namespace cabinet;

namespace {

// A small document: a title, then numbered lines across as many pages as they need.
class SampleDocument : public print::PageLayout
{
public:
    SampleDocument(const QPaintDevice& device, bool rightToLeft, int lines)
        : PageLayout(device, rightToLeft)
    {
        newPage();
        qreal y = m_top;
        y += addText(m_left, y, m_width,
                     rightToLeft ? QStringLiteral("عنوان") : QStringLiteral("Title"),
                     Style::Heading, 0, print::palette::kBlue) +
             mm(4);
        for (int i = 1; i <= lines; ++i) {
            const QString text = QStringLiteral("Line %1").arg(i);
            const qreal height = textHeight(Style::Body, m_width, text) + mm(2);
            if (y + height > m_bottom) {
                newPage();
                y = m_top;
            }
            addText(m_left, y, m_width, text, Style::Body);
            y += height;
            addLine(m_left, y - mm(1), m_left + m_width, print::palette::kRule);
        }
    }
};

print::DocumentFactory sample(bool rightToLeft, int lines)
{
    return [=](const QPaintDevice& device) {
        return std::make_unique<SampleDocument>(device, rightToLeft, lines);
    };
}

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
    return text;
}

} // namespace

class TestPageLayout : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;

private slots:
    void writesCopyableTextAcrossPages()
    {
        const QString path = m_dir.filePath(QStringLiteral("sample.pdf"));
        QVERIFY(print::writePdf(path, QStringLiteral("Sample"), sample(false, 120)));
        int pages = 0;
        const QString text = pdfText(path, &pages);
        QVERIFY(pages >= 2);
        QVERIFY(text.contains(QStringLiteral("Title")));
        QVERIFY(text.contains(QStringLiteral("Line 120")));
    }

    void writesArabic()
    {
        const QString path = m_dir.filePath(QStringLiteral("arabic.pdf"));
        QVERIFY(print::writePdf(path, QStringLiteral("Sample"), sample(true, 3)));
        int pages = 0;
        QString text = pdfText(path, &pages);
        text.remove(
            QRegularExpression(QStringLiteral("[\\s\\x{200E}\\x{200F}\\x{2066}-\\x{2069}]")));
        QVERIFY(text.contains(QStringLiteral("عنوان")));
    }

    void rendersPages()
    {
        const QList<QImage> pages = print::renderPages(sample(false, 3), 72);
        QCOMPARE(pages.size(), 1);
        QCOMPARE(pages.first().size(), QSize(595, 842));
        // Something was drawn: not every pixel is white.
        const QImage& page = pages.first();
        bool inked = false;
        for (int y = 0; y < page.height() && !inked; y += 4) {
            for (int x = 0; x < page.width() && !inked; x += 4) {
                inked = page.pixel(x, y) != qRgb(255, 255, 255);
            }
        }
        QVERIFY(inked);
    }
};

QTEST_MAIN(TestPageLayout)
#include "tst_page_layout.moc"

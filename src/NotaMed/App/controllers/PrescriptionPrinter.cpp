#include "PrescriptionPrinter.h"

#include "AppServices.h"
#include "PreviewFiles.h"

#include <QFile>
#include <QImage>
#include <QPrinter>
#include <QPrinterInfo>
#include <QSettings>
#include <QUuid>

#include <algorithm>
#include <utility>

namespace notamed::app {

namespace {

constexpr auto kPrinterKey = "print/printer";
constexpr auto kPaperKey = "print/paper";
constexpr int kPreviewDpi = 110;

// The prescription of consultation `id`, or nothing when it cannot be read.
std::optional<print::PrescriptionData> prescriptionData(const QString& id)
{
    AppServices* services = AppServices::instance();
    try {
        const auto consultation = services->consultations().findById(QUuid::fromString(id));
        if (!consultation) {
            return std::nullopt;
        }
        const auto patient = services->patients().findById(consultation->patientId);
        if (!patient) {
            return std::nullopt;
        }
        print::PrescriptionData data;
        data.practice = services->practice().get();
        if (!data.practice.logoFile.isEmpty()) {
            data.logo = QImage(services->images().pathOf(data.practice.logoFile)); // null if gone
        }
        data.patientName = patient->lastName.toUpper() + u' ' + patient->firstName;
        data.patientAge =
            patient->birthDate.isValid() ? core::ageOn(patient->birthDate, consultation->date) : -1;
        data.date = consultation->date;
        data.lines = consultation->lines;
        return data;
    } catch (const data::DataError& e) {
        qWarning("Cannot read the prescription: %s", e.what());
        return std::nullopt;
    }
}

} // namespace

PrescriptionPrinter::PrescriptionPrinter(QObject* parent)
    : QObject(parent)
    , m_paper(QSettings().value(kPaperKey).toString() == QStringLiteral("A4") ? QPageSize::A4
                                                                              : QPageSize::A5)
{
    findPrinters();
}

PrescriptionPrinter::~PrescriptionPrinter()
{
    removePreviewFiles();
}

void PrescriptionPrinter::setConsultationId(const QString& id)
{
    m_consultationId = id;
    emit consultationIdChanged();
    setError({});
    findPrinters();
    preparePreview(); // even for the same id: the consultation or the details may have changed
}

void PrescriptionPrinter::findPrinters()
{
    const QStringList printers = QPrinterInfo::availablePrinterNames();
    if (printers != m_printers) {
        m_printers = printers;
        emit printersChanged();
    }
    // The printer chosen last, while it is still there; else the system's default, else
    // the first one (a computer may have printers and no default).
    QString name = QSettings().value(kPrinterKey).toString();
    if (!m_printers.contains(name)) {
        name = QPrinterInfo::defaultPrinterName();
    }
    if (!m_printers.contains(name)) {
        name = m_printers.value(0);
    }
    if (name != m_printerName) {
        m_printerName = std::move(name);
        emit printerNameChanged();
    }
}

bool PrescriptionPrinter::letterheadMissing() const
{
    return m_data && !m_data->practice.preprintedPaper && m_data->practice.doctorName.isEmpty();
}

void PrescriptionPrinter::setPrinterName(const QString& name)
{
    if (name == m_printerName) {
        return;
    }
    m_printerName = name;
    QSettings().setValue(kPrinterKey, name);
    emit printerNameChanged();
}

QString PrescriptionPrinter::paper() const
{
    return m_paper == QPageSize::A4 ? QStringLiteral("A4") : QStringLiteral("A5");
}

void PrescriptionPrinter::setPaper(const QString& paper)
{
    const QPageSize::PageSizeId size =
        paper == QStringLiteral("A4") ? QPageSize::A4 : QPageSize::A5;
    if (size == m_paper) {
        return;
    }
    m_paper = size;
    QSettings().setValue(kPaperKey, this->paper());
    emit paperChanged();
    setError({});
    preparePreview();
}

bool PrescriptionPrinter::print()
{
    if (m_printerName.isEmpty()) {
        setError(tr("No printer is installed on this computer."));
        return false;
    }
    QPrinter printer(QPrinter::HighResolution);
    printer.setPrinterName(m_printerName);
    if (!printer.isValid()) {
        setError(tr("The printer “%1” cannot be found.").arg(m_printerName));
        return false;
    }
    return printOn(printer);
}

bool PrescriptionPrinter::printOn(QPrinter& printer)
{
    if (!m_data) {
        setError(tr("This prescription cannot be read."));
        return false;
    }
    printer.setDocName(tr("Prescription"));
    const QPageSize paper(m_data->pageSize);
    if (!printer.setPageSize(paper)) {
        setError(tr("This printer does not take %1 paper. Choose another printer or paper size.")
                     .arg(paper.name()));
        return false;
    }
    printer.setPageOrientation(QPageLayout::Portrait);
    printer.setFullPage(true); // the document places itself from the edge of the paper
    if (!print::paintDocumentPage(printer, print::prescription(*m_data), m_nextPage - 1)) {
        setError(tr("The prescription could not be printed. Check that the printer is on."));
        return false;
    }
    setError({});
    setNextPage(m_nextPage + 1);
    return true;
}

void PrescriptionPrinter::goBack()
{
    setError({});
    setNextPage(std::max(1, m_nextPage - 1));
}

void PrescriptionPrinter::setNextPage(int page)
{
    if (page != m_nextPage) {
        m_nextPage = page;
        emit nextPageChanged();
    }
}

void PrescriptionPrinter::preparePreview()
{
    removePreviewFiles();
    setNextPage(1);
    m_data = prescriptionData(m_consultationId);
    if (m_data) {
        m_data->pageSize = m_paper;
        const QList<QImage> images =
            print::renderPages(print::prescription(*m_data), kPreviewDpi, m_data->pageSize);
        // A new name each time, so the view never shows an older image it kept.
        const QString stem = QUuid::createUuid().toString(QUuid::WithoutBraces);
        for (int i = 0; i < images.size(); ++i) {
            const QString path = previewPath(QStringLiteral("%1-%2.png").arg(stem).arg(i + 1));
            if (path.isEmpty() || !images.at(i).save(path)) {
                qWarning("Cannot write the prescription preview");
                break;
            }
            m_pages << QUrl::fromLocalFile(path);
        }
    }
    emit pagesChanged();
}

void PrescriptionPrinter::removePreviewFiles()
{
    for (const QUrl& page : std::as_const(m_pages)) {
        QFile::remove(page.toLocalFile());
    }
    m_pages.clear();
}

void PrescriptionPrinter::setError(const QString& error)
{
    if (error != m_error) {
        m_error = error;
        emit errorChanged();
    }
}

} // namespace notamed::app

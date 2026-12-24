#pragma once

#include "print/Prescription.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

#include <optional>

class QPrinter;

namespace notamed::app {

// Prints a consultation's prescription: a preview of its pages, the printers to choose
// from (the one chosen last is remembered), and the printing itself.
class PrescriptionPrinter : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    // Setting it prepares the prescription and its preview.
    Q_PROPERTY(QString consultationId READ consultationId WRITE setConsultationId NOTIFY
                   consultationIdChanged FINAL)
    // The pages, as images to show; empty when the consultation cannot be read.
    Q_PROPERTY(QList<QUrl> pages READ pages NOTIFY pagesChanged FINAL)
    // The page print() prints, from 1; past the last one once all are printed. One page at a
    // time, so that the sheet can be turned over in between: even pages are backs.
    Q_PROPERTY(int nextPage READ nextPage NOTIFY nextPageChanged FINAL)
    // No letterhead to print and no pre-printed paper: the practice's details are missing.
    Q_PROPERTY(bool letterheadMissing READ letterheadMissing NOTIFY pagesChanged FINAL)
    // Read again with each prescription: a printer installed meanwhile shows up.
    Q_PROPERTY(QStringList printers READ printers NOTIFY printersChanged FINAL)
    Q_PROPERTY(
        QString printerName READ printerName WRITE setPrinterName NOTIFY printerNameChanged FINAL)
    // "A5" (the default) or "A4", remembered on this computer: the paper is the printer's.
    Q_PROPERTY(QString paper READ paper WRITE setPaper NOTIFY paperChanged FINAL)
    // "" unless the last printing failed.
    Q_PROPERTY(QString error READ error NOTIFY errorChanged FINAL)

public:
    explicit PrescriptionPrinter(QObject* parent = nullptr);
    ~PrescriptionPrinter() override;
    PrescriptionPrinter(const PrescriptionPrinter&) = delete;
    PrescriptionPrinter& operator=(const PrescriptionPrinter&) = delete;
    PrescriptionPrinter(PrescriptionPrinter&&) = delete;
    PrescriptionPrinter& operator=(PrescriptionPrinter&&) = delete;

    [[nodiscard]] QString consultationId() const { return m_consultationId; }
    void setConsultationId(const QString& id);
    [[nodiscard]] QList<QUrl> pages() const { return m_pages; }
    [[nodiscard]] int nextPage() const { return m_nextPage; }
    [[nodiscard]] bool letterheadMissing() const;
    [[nodiscard]] QStringList printers() const { return m_printers; }
    [[nodiscard]] QString printerName() const { return m_printerName; }
    void setPrinterName(const QString& name);
    [[nodiscard]] QString paper() const;
    void setPaper(const QString& paper);
    [[nodiscard]] QString error() const { return m_error; }

    // Prints `nextPage` on the chosen printer, then moves on to the following one. Returns
    // false, with `error` set, when it cannot.
    Q_INVOKABLE bool print();
    // The same on `printer`, set up as it is (a PDF file in tests), on the paper chosen.
    bool printOn(QPrinter& printer);
    // Back to the page printed last, to print it again.
    Q_INVOKABLE void goBack();

signals:
    void consultationIdChanged();
    void pagesChanged();
    void nextPageChanged();
    void printersChanged();
    void printerNameChanged();
    void paperChanged();
    void errorChanged();

private:
    void findPrinters();
    void preparePreview();
    void removePreviewFiles();
    void setNextPage(int page);
    void setError(const QString& error);

    QString m_consultationId;
    std::optional<print::PrescriptionData> m_data;
    QList<QUrl> m_pages;
    int m_nextPage = 1;
    QStringList m_printers;
    QString m_printerName;
    QPageSize::PageSizeId m_paper = QPageSize::A5;
    QString m_error;
};

} // namespace notamed::app

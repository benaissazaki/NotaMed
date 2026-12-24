#pragma once

#include "print/PageLayout.h"

#include <QImage>
#include <QList>
#include <QPageSize>
#include <QString>

#include <functional>
#include <memory>

class QPagedPaintDevice;

namespace notamed::print {

// Lays a document out on a page-sized device (a PDF writer or an image) and returns it.
// Documents are laid out in the device's units, so each output builds its own.
using DocumentFactory = std::function<std::unique_ptr<PageLayout>(const QPaintDevice& device)>;

// Lays the document out on `device` (a PDF writer or a printer, already set to the
// document's page size) and paints every page. Returns false when the device fails.
[[nodiscard]] bool paintDocument(QPagedPaintDevice& device, const DocumentFactory& document);

// The same for page `page` (from 0) alone. Returns false when there is no such page.
[[nodiscard]] bool paintDocumentPage(QPagedPaintDevice& device, const DocumentFactory& document,
                                     int page);

// Writes the document as a PDF at `filePath`, fonts embedded. Returns false when the
// file cannot be written.
[[nodiscard]] bool writePdf(const QString& filePath, const QString& title,
                            const DocumentFactory& document,
                            QPageSize::PageSizeId pageSize = QPageSize::A4);

// The document's pages as images at `dpi` (white background), for previews and tests.
[[nodiscard]] QList<QImage> renderPages(const DocumentFactory& document, int dpi = 150,
                                        QPageSize::PageSizeId pageSize = QPageSize::A4);

} // namespace notamed::print

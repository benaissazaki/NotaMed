#pragma once

#include "print/PageLayout.h"

#include <QImage>
#include <QList>
#include <QString>

#include <functional>
#include <memory>

namespace cabinet::print {

// Lays a document out on a page-sized device (a PDF writer or an image) and returns it.
// Documents are laid out in the device's units, so each output builds its own.
using DocumentFactory = std::function<std::unique_ptr<PageLayout>(const QPaintDevice& device)>;

// Writes the document as an A4 PDF at `filePath`, fonts embedded. Returns false when
// the file cannot be written.
[[nodiscard]] bool writePdf(const QString& filePath, const QString& title,
                            const DocumentFactory& document);

// The document's pages as images at `dpi` (white background), for previews and tests.
[[nodiscard]] QList<QImage> renderPages(const DocumentFactory& document, int dpi = 150);

} // namespace cabinet::print

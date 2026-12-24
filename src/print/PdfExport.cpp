#include "print/PdfExport.h"

#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>

#include <cmath>

namespace notamed::print {

namespace {

constexpr int kPdfResolution = 300;
constexpr qreal kInchesPerMetre = 39.3700787;

} // namespace

bool paintDocument(QPagedPaintDevice& device, const DocumentFactory& document)
{
    const std::unique_ptr<PageLayout> layout = document(device);
    QPainter painter;
    if (!layout || !painter.begin(&device)) {
        return false;
    }
    for (int page = 0; page < layout->pageCount(); ++page) {
        if (page > 0 && !device.newPage()) {
            return false;
        }
        layout->paintPage(painter, page);
    }
    return painter.end();
}

bool paintDocumentPage(QPagedPaintDevice& device, const DocumentFactory& document, int page)
{
    const std::unique_ptr<PageLayout> layout = document(device);
    QPainter painter;
    if (!layout || page < 0 || page >= layout->pageCount() || !painter.begin(&device)) {
        return false;
    }
    layout->paintPage(painter, page);
    return painter.end();
}

bool writePdf(const QString& filePath, const QString& title, const DocumentFactory& document,
              QPageSize::PageSizeId pageSize)
{
    QPdfWriter writer(filePath);
    writer.setResolution(kPdfResolution);
    writer.setPageLayout(QPageLayout(QPageSize(pageSize), QPageLayout::Portrait, {}));
    writer.setTitle(title);
    writer.setCreator(QStringLiteral("NotaMed"));
    return paintDocument(writer, document);
}

QList<QImage> renderPages(const DocumentFactory& document, int dpi, QPageSize::PageSizeId pageSize)
{
    QImage page(QPageSize(pageSize).sizePixels(dpi), QImage::Format_ARGB32_Premultiplied);
    const int dotsPerMetre = static_cast<int>(std::lround(dpi * kInchesPerMetre));
    page.setDotsPerMeterX(dotsPerMetre);
    page.setDotsPerMeterY(dotsPerMetre);

    QList<QImage> pages;
    const std::unique_ptr<PageLayout> layout = document(page);
    if (!layout) {
        return pages;
    }
    for (int index = 0; index < layout->pageCount(); ++index) {
        page.fill(Qt::white);
        QPainter painter(&page);
        layout->paintPage(painter, index);
        painter.end();
        pages << page.copy();
    }
    return pages;
}

} // namespace notamed::print

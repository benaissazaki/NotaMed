#include "print/PdfExport.h"

#include <QPageLayout>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>

#include <cmath>

namespace cabinet::print {

namespace {

constexpr int kPdfResolution = 300;
constexpr qreal kInchesPerMetre = 39.3700787;

} // namespace

bool writePdf(const QString& filePath, const QString& title, const DocumentFactory& document)
{
    QPdfWriter writer(filePath);
    writer.setResolution(kPdfResolution);
    writer.setPageLayout(QPageLayout(QPageSize(QPageSize::A4), QPageLayout::Portrait, {}));
    writer.setTitle(title);
    writer.setCreator(QStringLiteral("Cabinet"));

    const std::unique_ptr<PageLayout> layout = document(writer);
    QPainter painter;
    if (!layout || !painter.begin(&writer)) {
        return false;
    }
    for (int page = 0; page < layout->pageCount(); ++page) {
        if (page > 0 && !writer.newPage()) {
            return false;
        }
        layout->paintPage(painter, page);
    }
    return painter.end();
}

QList<QImage> renderPages(const DocumentFactory& document, int dpi)
{
    QImage page(QPageSize(QPageSize::A4).sizePixels(dpi), QImage::Format_ARGB32_Premultiplied);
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

} // namespace cabinet::print

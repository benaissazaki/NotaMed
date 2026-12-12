#include "print/PageLayout.h"

#include "print/Fonts.h"

#include <QFontMetricsF>
#include <QPaintDevice>
#include <QPainter>

namespace notamed::print {

namespace {

constexpr qreal kMillimetresPerInch = 25.4;

} // namespace

QString isolated(const QString& text)
{
    return text.isEmpty() ? text : QChar(0x2068) + text + QChar(0x2069); // FSI … PDI
}

QString leftToRight(const QString& text)
{
    return QChar(0x2066) + text + QChar(0x2069); // LRI … PDI
}

QString printedDate(const QDate& date)
{
    return date.isValid() ? leftToRight(date.toString(QStringLiteral("dd/MM/yyyy"))) : QString();
}

QString joined(const QStringList& parts)
{
    QStringList kept;
    for (const QString& part : parts) {
        if (!part.isEmpty()) {
            kept << part;
        }
    }
    return kept.join(QStringLiteral(" · "));
}

PageLayout::PageLayout(const QPaintDevice& device, bool rightToLeft, QPageSize::PageSizeId pageSize)
    : m_device(&device)
    , m_rightToLeft(rightToLeft)
    , m_dpi(device.logicalDpiY())
{
    const QSizeF size = QPageSize(pageSize).size(QPageSize::Millimeter);
    m_pageSize = QSizeF(mm(size.width()), mm(size.height()));
    m_left = mm(18);
    m_width = m_pageSize.width() - (2 * m_left);
    m_top = mm(16);
    m_bottom = m_pageSize.height() - mm(22);
}

void PageLayout::paintPage(QPainter& painter, int page) const
{
    if (page < 0 || page >= pageCount()) {
        return;
    }
    painter.save();
    // Laid out in square units of the vertical resolution: a device whose dots are not
    // square (some printers) gets them stretched to its own horizontal resolution.
    if (const QPaintDevice* device = painter.device(); device != nullptr) {
        painter.scale(static_cast<qreal>(device->logicalDpiX()) / device->logicalDpiY(), 1.0);
    }
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    painter.setLayoutDirection(m_rightToLeft ? Qt::RightToLeft : Qt::LeftToRight);
    for (const Operation& op : m_pages[static_cast<std::size_t>(page)]) {
        const QColor color = op.color.isValid() ? op.color : m_ink;
        switch (op.kind) {
        case Operation::Kind::Text:
            painter.setFont(font(op.style));
            painter.setPen(color);
            painter.drawText(op.rect, op.flags, op.text);
            break;
        case Operation::Kind::Line:
            painter.setPen(QPen(color, mm(0.25)));
            painter.drawLine(op.rect.topLeft(), op.rect.topRight());
            break;
        case Operation::Kind::Fill:
            painter.fillRect(op.rect, color);
            break;
        case Operation::Kind::Frame:
            painter.setPen(QPen(color, mm(0.3)));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(op.rect, mm(2), mm(2));
            break;
        case Operation::Kind::Image:
            painter.setRenderHint(QPainter::SmoothPixmapTransform);
            painter.drawImage(op.rect, op.image);
            break;
        }
    }
    painter.restore();
}

QFont PageLayout::font(Style style) const
{
    const FontFamilies& f = fontFamilies();
    const bool rtl = m_rightToLeft;
    // Inter first in every language: Arabic letters fall back to IBM Plex Sans Arabic,
    // while digits and Latin text stay in Inter (Plex Arabic shapes digits inside Arabic
    // runs with glyphs that have no Unicode mapping, so they would vanish when copied).
    const QStringList sans{f.sans, f.arabicSans};
    // Fraunces for Latin titles; Arabic falls back to IBM Plex Sans Arabic, not Amiri,
    // whose calligraphic ligatures cannot be copied back out of the PDF as letters.
    const QStringList serif{f.serif, f.arabicSans};
    QFont font;
    font.setFamilies(sans);
    font.setPointSizeF(9.5);
    // Alternate glyphs have no Unicode mapping in the PDF, so text copied from it would
    // lose characters: Inter's contextual alternates (hyphen and "+" next to digits) and
    // Fraunces' "wonky" m and n.
    font.setFeature(QFont::Tag("calt"), 0);
    font.setVariableAxis(QFont::Tag("WONK"), 0);
    font.setFeature(QFont::Tag("rvrn"), 0);
    switch (style) {
    case Style::Body:
        break;
    case Style::BodyBold:
        font.setWeight(QFont::DemiBold);
        break;
    case Style::Small:
    case Style::Muted:
        font.setPointSizeF(8);
        break;
    case Style::SmallBold:
        font.setPointSizeF(8);
        font.setWeight(QFont::DemiBold);
        break;
    case Style::Heading:
        font.setFamilies(serif);
        font.setPointSizeF(rtl ? 26 : 22);
        font.setWeight(QFont::DemiBold);
        if (!rtl) {
            font.setLetterSpacing(QFont::PercentageSpacing, 108);
        }
        break;
    case Style::Name:
        font.setFamilies(serif);
        font.setPointSizeF(rtl ? 16 : 14);
        font.setWeight(QFont::DemiBold);
        break;
    case Style::TableHeader:
        font.setPointSizeF(8);
        font.setWeight(QFont::DemiBold);
        break;
    case Style::Total:
        font.setPointSizeF(11);
        font.setWeight(QFont::Bold);
        break;
    case Style::Stamp:
        font.setPointSizeF(50);
        font.setWeight(QFont::Bold);
        break;
    case Style::SansHeading:
        font.setPointSizeF(16);
        font.setWeight(QFont::Bold);
        font.setLetterSpacing(QFont::PercentageSpacing, 106);
        break;
    case Style::SansName:
        font.setPointSizeF(12.5);
        font.setWeight(QFont::Bold);
        break;
    }
    return font;
}

qreal PageLayout::mm(qreal millimetres) const
{
    return millimetres * m_dpi / kMillimetresPerInch;
}

qreal PageLayout::textHeight(Style style, qreal width, const QString& text) const
{
    if (text.isEmpty()) {
        return 0;
    }
    const QFontMetricsF metrics(font(style), m_device);
    return metrics.boundingRect(QRectF(0, 0, width, 1e7), Qt::TextWordWrap | Qt::AlignLeft, text)
        .height();
}

QRectF PageLayout::place(qreal x, qreal y, qreal width, qreal height) const
{
    const qreal left = m_rightToLeft ? m_pageSize.width() - x - width : x;
    return {left, y, width, height};
}

void PageLayout::add(Operation op)
{
    m_pages[m_current].push_back(std::move(op));
}

qreal PageLayout::addText(qreal x, qreal y, qreal width, const QString& text, Style style,
                          int alignment, const QColor& color)
{
    if (text.isEmpty()) {
        return 0;
    }
    const qreal height = textHeight(style, width, text);
    Operation op;
    op.kind = Operation::Kind::Text;
    op.rect = place(x, y, width, height);
    op.text = text;
    op.style = style;
    // Left and right are logical: the painter's layout direction mirrors them.
    op.flags = (alignment != 0 ? alignment : Qt::AlignLeft) | Qt::AlignTop | Qt::TextWordWrap;
    op.color = color;
    if (!op.color.isValid() && style == Style::Muted) {
        op.color = palette::kMuted;
    }
    add(std::move(op));
    return height;
}

void PageLayout::addLine(qreal x1, qreal y, qreal x2, const QColor& color)
{
    Operation op;
    op.kind = Operation::Kind::Line;
    op.rect = place(x1, y, x2 - x1, 0);
    op.color = color;
    add(std::move(op));
}

void PageLayout::addFill(qreal x, qreal y, qreal width, qreal height, const QColor& color)
{
    Operation op;
    op.kind = Operation::Kind::Fill;
    op.rect = place(x, y, width, height);
    op.color = color;
    add(std::move(op));
}

void PageLayout::addFrame(qreal x, qreal y, qreal width, qreal height, const QColor& color)
{
    Operation op;
    op.kind = Operation::Kind::Frame;
    op.rect = place(x, y, width, height);
    op.color = color;
    add(std::move(op));
}

void PageLayout::addImage(qreal x, qreal y, qreal width, qreal height, const QImage& image)
{
    if (image.isNull() || width <= 0 || height <= 0) {
        return;
    }
    const QSizeF fitted = QSizeF(image.size()).scaled(width, height, Qt::KeepAspectRatio);
    Operation op;
    op.kind = Operation::Kind::Image;
    op.rect = place(x + ((width - fitted.width()) / 2), y + ((height - fitted.height()) / 2),
                    fitted.width(), fitted.height());
    op.image = image;
    add(std::move(op));
}

void PageLayout::newPage()
{
    m_pages.emplace_back();
    m_current = m_pages.size() - 1;
}

void PageLayout::setCurrentPage(int page)
{
    m_current = static_cast<std::size_t>(page);
}

} // namespace notamed::print

#pragma once

#include <QColor>
#include <QDate>
#include <QFont>
#include <QImage>
#include <QPageSize>
#include <QRectF>
#include <QSizeF>
#include <QString>
#include <QStringList>

#include <vector>

class QPainter;
class QPaintDevice;

namespace cabinet::print {

// Casbah palette, print-friendly: ink on white, blue only for titles.
namespace palette {
inline const QColor kInk(0x1B, 0x24, 0x33);
inline const QColor kMuted(0x5B, 0x64, 0x72);
inline const QColor kBlue(0x1D, 0x4E, 0x89);
inline const QColor kRule(0xD6, 0xCF, 0xC1);
inline const QColor kHeaderFill(0xF4, 0xF1, 0xEA);
} // namespace palette

// Unicode isolates: values keep their own direction inside text of the other direction
// (a number inside Arabic text, an Arabic name inside French).
[[nodiscard]] QString isolated(const QString& text);
[[nodiscard]] QString leftToRight(const QString& text);
// "05/01/2026", left to right; "" for an invalid date.
[[nodiscard]] QString printedDate(const QDate& date);
// Non-empty parts joined with " · ".
[[nodiscard]] QString joined(const QStringList& parts);

// A document laid out once on pages of one size (A4 unless told), then painted page by page: text,
// rules, fills and frames recorded per page in the device units of `device`, so it paints
// identically on a PDF writer or an image of that size. Positions are logical (start side = left)
// and mirrored for right-to-left documents when recorded.
class PageLayout
{
public:
    virtual ~PageLayout() = default;
    PageLayout(const PageLayout&) = delete;
    PageLayout& operator=(const PageLayout&) = delete;

    [[nodiscard]] int pageCount() const { return static_cast<int>(m_pages.size()); }
    // Paints page `page` (from 0) with a painter on a page-sized device.
    virtual void paintPage(QPainter& painter, int page) const;

protected:
    enum class Style
    {
        Body,
        BodyBold,
        Small,
        SmallBold,
        Muted,
        Heading, // the document title
        Name,    // the seller's name
        TableHeader,
        Total,
        Stamp,       // across the page
        SansHeading, // a title in the body's font
        SansName,    // a name in the body's font
    };

    PageLayout(const QPaintDevice& device, bool rightToLeft,
               QPageSize::PageSizeId pageSize = QPageSize::A4);

    [[nodiscard]] bool rightToLeft() const { return m_rightToLeft; }
    [[nodiscard]] QSizeF pageSize() const { return m_pageSize; }
    [[nodiscard]] QFont font(Style style) const;
    [[nodiscard]] qreal mm(qreal millimetres) const;
    [[nodiscard]] qreal textHeight(Style style, qreal width, const QString& text) const;

    // Each returns the height of what it added.
    qreal addText(qreal x, qreal y, qreal width, const QString& text, Style style,
                  int alignment = 0, const QColor& color = {});
    void addLine(qreal x1, qreal y, qreal x2, const QColor& color);
    void addFill(qreal x, qreal y, qreal width, qreal height, const QColor& color);
    void addFrame(qreal x, qreal y, qreal width, qreal height, const QColor& color);
    // An image scaled to fit the box, keeping its proportions, centered in it.
    void addImage(qreal x, qreal y, qreal width, qreal height, const QImage& image);
    void newPage();
    // Operations are added to this page (from 0) from now on.
    void setCurrentPage(int page);

    // The colour of text and lines given none.
    QColor m_ink = palette::kInk;

    // Content area, logical.
    qreal m_left = 0;
    qreal m_width = 0;
    qreal m_top = 0;
    qreal m_bottom = 0; // last usable y before the footer

private:
    struct Operation
    {
        enum class Kind
        {
            Text,
            Line,
            Fill,
            Frame,
            Image,
        };
        Kind kind = Kind::Text;
        QRectF rect;
        QString text;
        QImage image;
        Style style = Style::Body;
        int flags = 0;
        QColor color;
    };

    using Page = std::vector<Operation>;

    [[nodiscard]] QRectF place(qreal x, qreal y, qreal width, qreal height) const;
    void add(Operation op);

    const QPaintDevice* m_device;
    bool m_rightToLeft = false;
    qreal m_dpi = 300;
    QSizeF m_pageSize;
    std::vector<Page> m_pages;
    std::size_t m_current = 0;
};

} // namespace cabinet::print

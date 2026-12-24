#include "print/Prescription.h"

#include <QCoreApplication>

#include <algorithm>

namespace notamed::print {

namespace {

class PrescriptionLayout : public PageLayout
{
    // The context lupdate gives this class: the full name.
    Q_DECLARE_TR_FUNCTIONS(notamed::print::PrescriptionLayout)

public:
    PrescriptionLayout(const QPaintDevice& device, const PrescriptionData& data)
        : PageLayout(device, false, data.pageSize)
        , m_data(data)
    {
        const bool small = data.pageSize == QPageSize::A5;
        m_left = mm(small ? 14 : 18);
        m_width = pageSize().width() - (2 * m_left);
        m_top = mm(small ? 12 : 16);
        m_margin = mm(small ? 14 : 18);
        m_ink = Qt::black; // plain black, as on any prescription

        qreal y = startPage();
        int number = 0;
        for (const core::ConsultationLine& line : m_data.lines) {
            ++number;
            const QString name = QStringLiteral("%1.  %2").arg(number).arg(line.medicationName);
            const qreal indent = mm(6);
            // The duration floats at the right of the name, which wraps before it.
            const bool timed = !line.duration.isEmpty();
            const qreal durationWidth = timed ? mm(30) : 0;
            const qreal nameWidth = timed ? m_width - durationWidth - mm(4) : m_width;
            const qreal nameHeight =
                std::max(textHeight(Style::BodyBold, nameWidth, name),
                         timed ? textHeight(Style::Body, durationWidth, line.duration) : 0);
            // Without the space that follows: the last medication needs none.
            const qreal height =
                nameHeight + mm(1) + textHeight(Style::Body, m_width - indent, line.quantity);
            if (y + height > m_bottom) {
                y = startPage();
            }
            addText(m_left, y, nameWidth, name, Style::BodyBold);
            if (timed) {
                addText(m_left + m_width - durationWidth, y, durationWidth, line.duration,
                        Style::Body, Qt::AlignRight);
            }
            y += nameHeight;
            y += addText(m_left + indent, y + mm(1), m_width - indent, line.quantity, Style::Body);
            y += mm(5);
        }

        if (pageCount() > 1) {
            for (int page = 0; page < pageCount(); ++page) {
                setCurrentPage(page);
                const bool overleaf = !isBack(page) && page + 1 < pageCount();
                const QString pageNumber = tr("Page %1 of %2").arg(page + 1).arg(pageCount());
                addText(m_left, std::min(bottom(page) + mm(5), blankFrom(page) - mm(5)), m_width,
                        overleaf ? joined({pageNumber, tr("continued overleaf")}) : pageNumber,
                        Style::Small, Qt::AlignHCenter);
            }
        }
    }

private:
    // Sheets are printed on both sides: every second page is the back of the one before.
    [[nodiscard]] static bool isBack(int page) { return page % 2 == 1; }

    // Where the footer of pre-printed paper starts, or the end of the page. (Its back is
    // blank.)
    [[nodiscard]] qreal blankFrom(int page) const
    {
        const core::Practice& practice = m_data.practice;
        const bool footer = practice.preprintedPaper && !isBack(page);
        return pageSize().height() - (footer ? mm(practice.footerSpaceMm) : 0);
    }

    // Where the medications of a page end, leaving room for the page number.
    [[nodiscard]] qreal bottom(int page) const
    {
        return std::min(pageSize().height() - m_margin, blankFrom(page) - mm(7));
    }

    // A new page with its top: letterhead, date, patient and title, or for the back of a
    // sheet only the patient and date. Returns where the medications start.
    qreal startPage()
    {
        newPage();
        m_bottom = bottom(pageCount() - 1);
        const core::Practice& practice = m_data.practice;
        qreal y = m_top;
        if (isBack(pageCount() - 1)) {
            const QString date = practice.printDate ? printedDate(m_data.date) : QString();
            return y +
                   addText(m_left, y, m_width, joined({m_data.patientName, date}),
                           Style::BodyBold) +
                   mm(6);
        }
        if (practice.preprintedPaper) {
            y = std::max(m_top, mm(practice.headerSpaceMm));
        } else {
            // The logo at the right, as large as its box allows; the text beside it.
            qreal textWidth = m_width;
            qreal logoBottom = y;
            if (!m_data.logo.isNull()) {
                const QSizeF logo =
                    QSizeF(m_data.logo.size()).scaled(mm(32), mm(24), Qt::KeepAspectRatio);
                addImage(m_left + m_width - logo.width(), y, logo.width(), logo.height(),
                         m_data.logo);
                textWidth -= logo.width() + mm(6);
                logoBottom = y + logo.height();
            }
            y += addText(m_left, y, textWidth, practice.doctorName, Style::SansName);
            y += addText(m_left, y + mm(0.5), textWidth, practice.specialty, Style::Body);
            if (!practice.orderNumber.isEmpty()) {
                y += addText(m_left, y + mm(0.5), textWidth,
                             tr("Order no. %1").arg(isolated(practice.orderNumber)), Style::Small) +
                     mm(0.5);
            }
            y += mm(1.5);
            y += addText(m_left, y, textWidth, practice.address, Style::Small);
            if (!practice.phone.isEmpty()) {
                y += addText(m_left, y, textWidth, tr("Tel. %1").arg(leftToRight(practice.phone)),
                             Style::Small);
            }
            y = std::max(y, logoBottom) + mm(3);
            addLine(m_left, y, m_left + m_width, m_ink);
            y += mm(4);
        }

        if (practice.printDate) {
            addText(m_left, y, m_width, tr("On %1").arg(printedDate(m_data.date)), Style::Body,
                    Qt::AlignRight);
            y += mm(7);
        }
        const QString age =
            m_data.patientAge >= 0 ? tr("%n year(s) old", nullptr, m_data.patientAge) : QString();
        y += addText(m_left, y, m_width, joined({m_data.patientName, age}), Style::BodyBold);
        y += mm(6);
        if (practice.printTitle) {
            y += addText(m_left, y, m_width, tr("PRESCRIPTION"), Style::SansHeading,
                         Qt::AlignHCenter);
            y += mm(7);
        }
        return y;
    }

    const PrescriptionData& m_data;
    qreal m_margin = 0; // at the bottom
};

} // namespace

DocumentFactory prescription(PrescriptionData data)
{
    return [data = std::move(data)](const QPaintDevice& device) {
        return std::make_unique<PrescriptionLayout>(device, data);
    };
}

} // namespace notamed::print

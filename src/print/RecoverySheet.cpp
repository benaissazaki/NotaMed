#include "print/RecoverySheet.h"

#include <QCoreApplication>

namespace notamed::print {

namespace {

class RecoverySheetLayout : public PageLayout
{
    // The context lupdate gives this class: the full name.
    Q_DECLARE_TR_FUNCTIONS(notamed::print::RecoverySheetLayout)

public:
    RecoverySheetLayout(const QPaintDevice& device, const RecoverySheetData& data)
        : PageLayout(device, false, data.pageSize)
    {
        m_ink = Qt::black;
        newPage();
        qreal y = m_top;
        y += addText(m_left, y, m_width, tr("NotaMed recovery code"), Style::SansName);
        y += mm(2);
        y += addText(m_left, y, m_width, tr("On %1").arg(printedDate(data.date)), Style::Body);
        y += mm(10);
        // Two lines, in groups of four: easy to read back.
        const QStringList groups = data.code.split(u'-');
        const qsizetype half = (groups.size() + 1) / 2;
        for (const QStringList& line : {groups.first(half), groups.sliced(half)}) {
            y += addText(m_left, y, m_width, line.join(QStringLiteral("  –  ")), Style::SansHeading,
                         Qt::AlignHCenter);
            y += mm(3);
        }
        y += mm(8);
        y += addText(m_left, y, m_width,
                     tr("If you forget your password, this code opens your data and your backups."),
                     Style::BodyBold);
        y += mm(3);
        addText(m_left, y, m_width,
                tr("Keep this sheet in a safe place, away from the computer and the USB stick. "
                   "Whoever has it can read your patients' files. Without the password and "
                   "without this code, nobody can open them again."),
                Style::Body);
    }
};

} // namespace

DocumentFactory recoverySheet(RecoverySheetData data)
{
    return [data = std::move(data)](const QPaintDevice& device) {
        return std::make_unique<RecoverySheetLayout>(device, data);
    };
}

} // namespace notamed::print

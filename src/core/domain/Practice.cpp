#include "core/domain/Practice.h"

#include <QRegularExpression>

#include <algorithm>

namespace notamed::core {

Practice normalized(Practice practice)
{
    practice.doctorName = practice.doctorName.simplified();
    practice.specialty = practice.specialty.simplified();
    practice.orderNumber = practice.orderNumber.simplified();
    practice.address = practice.address.trimmed();
    practice.phone = practice.phone.simplified();
    practice.headerSpaceMm = std::clamp(practice.headerSpaceMm, 0, kMaxHeaderSpaceMm);
    practice.footerSpaceMm = std::clamp(practice.footerSpaceMm, 0, kMaxFooterSpaceMm);
    practice.textColor = practice.textColor.trimmed().toLower();
    static const QRegularExpression color(QStringLiteral("\\A#[0-9a-f]{6}\\z"));
    if (!color.match(practice.textColor).hasMatch()) {
        practice.textColor = Practice{}.textColor;
    }
    return practice;
}

} // namespace notamed::core

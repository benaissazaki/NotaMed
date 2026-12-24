#include "core/domain/Practice.h"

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
    return practice;
}

} // namespace notamed::core

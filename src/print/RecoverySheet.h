#pragma once

#include "print/PdfExport.h"

#include <QDate>
#include <QPageSize>
#include <QString>

namespace notamed::print {

// The sheet to keep away from the computer: the recovery code, what it is for, and when it was
// made (a later one replaces it).
struct RecoverySheetData
{
    QString code; // "7KQ2-M9XF-…"
    QDate date;
    QPageSize::PageSizeId pageSize = QPageSize::A5;
};

[[nodiscard]] DocumentFactory recoverySheet(RecoverySheetData data);

} // namespace notamed::print

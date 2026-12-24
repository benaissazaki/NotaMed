#pragma once

#include "core/domain/Consultation.h"
#include "core/domain/Practice.h"
#include "print/PdfExport.h"

#include <QDate>
#include <QImage>
#include <QPageSize>
#include <QString>

#include <vector>

namespace notamed::print {

// What a prescription shows.
struct PrescriptionData
{
    core::Practice practice; // its letterhead, or the blank space of pre-printed paper
    QImage logo;             // at the top right of the letterhead; null for none
    QString patientName;     // "BENALI Fatima"
    int patientAge = -1;     // in years at the consultation; -1 when unknown
    QDate date;
    std::vector<core::ConsultationLine> lines;
    // A5, the size of a prescription pad, or A4. The text keeps its size on both; A4 has
    // wider margins.
    QPageSize::PageSizeId pageSize = QPageSize::A5;
};

// The prescription: the letterhead with the logo at its right (or blank space for both, on
// pre-printed paper), the date, the patient, then the numbered medications with their
// quantities and durations, on as many pages as they need. Pages are the two sides of each
// sheet: a back has only the patient and date at its top, and none of the blank space of
// pre-printed paper. With several, each carries "Page n of N".
[[nodiscard]] DocumentFactory prescription(PrescriptionData data);

} // namespace notamed::print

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
// pre-printed paper), the date, the patient, then
// the numbered medications with their quantities and durations, on as many pages as they need.
// Every page repeats the top, and carries "Page n of N" when there are several.
[[nodiscard]] DocumentFactory prescription(PrescriptionData data);

} // namespace notamed::print

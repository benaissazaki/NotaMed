#pragma once

#include <QString>

namespace notamed::core {

// The practice's details, printed at the top of prescriptions, and the paper they are
// printed on.
struct Practice
{
    QString doctorName;  // "Dr Karim Haddad"
    QString specialty;   // "Médecine générale"
    QString orderNumber; // with the medical council; free text, "" for none
    QString address;     // may span lines
    QString phone;
    QString logoFile; // in the images store, printed at the top right; "" for none
    // The paper already carries the letterhead: leave `headerSpaceMm` blank at the top
    // instead of printing these details.
    bool preprintedPaper = false;
    int headerSpaceMm = 45;
    bool printDate = true;
    bool printTitle = true; // "Ordonnance", above the medications

    bool operator==(const Practice&) const = default;
};

inline constexpr int kMaxHeaderSpaceMm = 120; // more than half of an A5 page

// Trimmed, and the header space within 0 to kMaxHeaderSpaceMm.
[[nodiscard]] Practice normalized(Practice practice);

} // namespace notamed::core

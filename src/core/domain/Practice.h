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
    // instead of printing these details, and `footerSpaceMm` at the bottom.
    bool preprintedPaper = false;
    int headerSpaceMm = 45;
    int footerSpaceMm = 0;
    bool printDate = true;
    bool printTitle = true;                        // "Ordonnance", above the medications
    QString textColor = QStringLiteral("#000000"); // "#rrggbb", of all the text printed

    bool operator==(const Practice&) const = default;
};

inline constexpr int kMaxHeaderSpaceMm = 120; // more than half of an A5 page
inline constexpr int kMaxFooterSpaceMm = 60;

// Trimmed, the header and footer spaces within 0 to their maximum, and black in place of a
// color that is not one.
[[nodiscard]] Practice normalized(Practice practice);

} // namespace notamed::core

#pragma once

#include <QString>
#include <QtTypes>

#include <optional>

// Decimal numbers typed in forms, stored as scaled integers (amounts in minor units,
// quantities in thousandths).
namespace notamed::core {

// Parses a non-negative number with at most `decimals` decimals into an integer scaled
// by 10^decimals: "1 500,5" -> 150050 with 2 decimals. Accepts ',' or '.' as decimal
// separator and ignores spaces (including non-breaking ones). Returns nullopt for an
// empty, malformed or too large value.
[[nodiscard]] std::optional<qint64> parseDecimal(const QString& text, int decimals);

// The value back as text for editing: ',' as decimal separator, no grouping, trailing
// zero decimals dropped. 150050 with 2 decimals -> "1500,5"; 150000 -> "1500".
[[nodiscard]] QString formatDecimal(qint64 value, int decimals);

} // namespace notamed::core

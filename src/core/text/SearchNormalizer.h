#pragma once

#include <QString>
#include <QStringView>

namespace notamed::core {

// Canonical form of text for searching, stored beside searchable records. Works for
// Latin and Arabic text:
//  - Latin: accents removed (ı ł ø đ ħ included), case folded ("Éric" -> "eric")
//  - Arabic: diacritics (tashkeel) and tatweel removed, hamza and madda carriers reduced
//    to their base letter (أ إ آ -> ا, ؤ -> و, ئ -> ي), ٱ -> ا, ة -> ه, ى -> ي
//  - Arabic-Indic digits mapped to Western digits
//  - whitespace simplified
[[nodiscard]] QString normalizeForSearch(QStringView text);

// The heading a text sorts under in an alphabetical list, from its search form: "E" for
// "eric", "#" when it does not start with a letter.
[[nodiscard]] QString initialOf(QStringView searchText);

} // namespace notamed::core

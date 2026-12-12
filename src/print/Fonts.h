#pragma once

#include <QString>

namespace notamed::print {

// Families of the bundled fonts (resources/), loaded on first use. Requires a
// QGuiApplication.
struct FontFamilies
{
    QString sans;       // Inter
    QString arabicSans; // IBM Plex Sans Arabic
    QString serif;      // Fraunces
};

[[nodiscard]] const FontFamilies& fontFamilies();

} // namespace notamed::print

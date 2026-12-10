#include "print/Fonts.h"

#include <QFontDatabase>
#include <QStringList>

namespace cabinet::print {

namespace {

// Loads the font files and returns the family they define, or `fallback`.
QString load(const QStringList& files, const QString& fallback)
{
    QString family;
    for (const QString& file : files) {
        const int id = QFontDatabase::addApplicationFont(file);
        const QStringList families = QFontDatabase::applicationFontFamilies(id);
        if (family.isEmpty() && !families.isEmpty()) {
            family = families.front();
        }
    }
    return family.isEmpty() ? fallback : family;
}

} // namespace

const FontFamilies& fontFamilies()
{
    static const FontFamilies families{
        load({QStringLiteral(":/fonts/inter/Inter-Variable.ttf")}, QStringLiteral("Inter")),
        load({QStringLiteral(":/fonts/ibm-plex-sans-arabic/IBMPlexSansArabic-Regular.ttf"),
              QStringLiteral(":/fonts/ibm-plex-sans-arabic/IBMPlexSansArabic-Medium.ttf"),
              QStringLiteral(":/fonts/ibm-plex-sans-arabic/IBMPlexSansArabic-SemiBold.ttf"),
              QStringLiteral(":/fonts/ibm-plex-sans-arabic/IBMPlexSansArabic-Bold.ttf")},
             QStringLiteral("IBM Plex Sans Arabic")),
        load({QStringLiteral(":/fonts/fraunces/Fraunces-Variable.ttf")},
             QStringLiteral("Fraunces")),
    };
    return families;
}

} // namespace cabinet::print

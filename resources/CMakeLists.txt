# Bundled fonts (SIL Open Font License, see each folder's OFL.txt), shared by the UI
# (NotaMed.Theme) and the PDF renderer (notamed_print). Embedded under :/fonts.
qt_add_library(notamed_fonts STATIC Fonts.cpp)
qt_add_resources(notamed_fonts "fonts"
    PREFIX "/fonts"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/fonts"
    FILES
        fonts/fraunces/Fraunces-Variable.ttf
        fonts/fraunces/Fraunces-Italic-Variable.ttf
        fonts/inter/Inter-Variable.ttf
        fonts/amiri/Amiri-Regular.ttf
        fonts/amiri/Amiri-Bold.ttf
        fonts/ibm-plex-sans-arabic/IBMPlexSansArabic-Regular.ttf
        fonts/ibm-plex-sans-arabic/IBMPlexSansArabic-Medium.ttf
        fonts/ibm-plex-sans-arabic/IBMPlexSansArabic-SemiBold.ttf
        fonts/ibm-plex-sans-arabic/IBMPlexSansArabic-Bold.ttf
)
target_link_libraries(notamed_fonts PUBLIC Qt6::Core)

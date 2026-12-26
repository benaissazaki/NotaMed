# Printed documents, drawn with QPainter on A4 pages in the document's own language.
# Depends on core and QtGui only; the App module calls it.
qt_add_library(notamed_print STATIC
    Fonts.h
    Fonts.cpp
    PageLayout.h
    PageLayout.cpp
    PdfExport.h
    PdfExport.cpp
    Prescription.h
    Prescription.cpp
    RecoverySheet.h
    RecoverySheet.cpp
)

target_include_directories(notamed_print PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(notamed_print PUBLIC notamed_core Qt6::Gui PRIVATE notamed_fonts)
notamed_enable_warnings(notamed_print)

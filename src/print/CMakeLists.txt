# Printed documents, drawn with QPainter on A4 pages in the document's own language.
# Depends on core and QtGui only; the App module calls it.
qt_add_library(cabinet_print STATIC
    Fonts.h
    Fonts.cpp
    PageLayout.h
    PageLayout.cpp
    PdfExport.h
    PdfExport.cpp
    Prescription.h
    Prescription.cpp
)

target_include_directories(cabinet_print PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(cabinet_print PUBLIC cabinet_core Qt6::Gui PRIVATE cabinet_fonts)
cabinet_enable_warnings(cabinet_print)

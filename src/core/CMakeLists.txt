# Domain model and business rules: QtCore only, no UI, no SQL.
qt_add_library(notamed_core STATIC
    text/SearchNormalizer.h
    text/SearchNormalizer.cpp
    money/DecimalInput.h
    money/DecimalInput.cpp
    licensing/License.h
    licensing/License.cpp
    domain/Patient.h
    domain/Patient.cpp
    domain/Medication.h
    domain/Medication.cpp
    domain/Consultation.h
    domain/Consultation.cpp
    domain/Practice.h
    domain/Practice.cpp
)

target_include_directories(notamed_core PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(notamed_core PUBLIC Qt6::Core PRIVATE monocypher)
notamed_enable_warnings(notamed_core)

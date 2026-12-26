# Adds patients and consultations from CSV files, to migrate a practice. Shipped with the
# application, but not part of its interface.
qt_add_library(notamed_import_lib STATIC
    Csv.h
    Csv.cpp
    Importer.h
    Importer.cpp
    HiddenInput.h
    HiddenInput.cpp
)
target_include_directories(notamed_import_lib PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_link_libraries(notamed_import_lib PUBLIC notamed_data)
notamed_enable_warnings(notamed_import_lib)

qt_add_executable(notamed_import main.cpp)
target_link_libraries(notamed_import PRIVATE notamed_import_lib)
notamed_enable_warnings(notamed_import)

# Beside the application, in both releases. Windows: the installer copies dist\ whole.
if(WIN32)
    install(TARGETS notamed_import RUNTIME DESTINATION bin COMPONENT app)
elseif(UNIX AND NOT APPLE)
    include(GNUInstallDirs)
    install(TARGETS notamed_import RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

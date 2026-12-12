cmake_minimum_required(VERSION 3.25)

project(Cabinet
    VERSION 0.1.0
    DESCRIPTION "Cabinet"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CABINET_BUILD_TESTS "Build unit tests" ON)
option(CABINET_ENABLE_LICENSING "Require a licence key (tools/license); unlicensed apps are read-only" ON)
option(CABINET_ENABLE_SANITIZERS "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

find_package(Qt6 6.9 REQUIRED COMPONENTS
    Core
    Gui
    Qml
    Quick
    QuickControls2
    PrintSupport
    Network
    LinguistTools
)

# QML modules are written to build/<preset>/qml/<URI path> so tools and tests find them.
set(QT_QML_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/qml")

qt_standard_project_setup(
    REQUIRES 6.9
    I18N_SOURCE_LANGUAGE en
    I18N_TRANSLATED_LANGUAGES fr
)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
include(CompilerWarnings)
include(Sanitizers)
include(Dependencies)

add_subdirectory(resources)
add_subdirectory(src)
add_subdirectory(tools/license)

if(CABINET_BUILD_TESTS)
    find_package(Qt6 REQUIRED COMPONENTS Test QuickTest)
    enable_testing()
    add_subdirectory(tests)
endif()

# Translations: strings are extracted from every UI target; compiled .qm files are
# embedded under :/i18n into the executable (and the app tests, which load the UI).
set(cabinet_translated_targets cabinet)
if(CABINET_BUILD_TESTS)
    list(APPEND cabinet_translated_targets tst_app)
endif()
qt_add_translations(
    TARGETS ${cabinet_translated_targets}
    SOURCE_TARGETS
        cabinet_theme
        cabinet_style
        cabinet_components
        cabinet_appmodule
        cabinet_print
    TS_FILE_DIR "${PROJECT_SOURCE_DIR}/translations"
    TS_FILE_BASE app
    RESOURCE_PREFIX "/i18n"
    NO_GENERATE_PLURALS_TS_FILE
)

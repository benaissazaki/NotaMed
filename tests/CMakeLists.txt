# QtPdf reads printed documents back.
find_package(Qt6 REQUIRED COMPONENTS Pdf)

# notamed_add_test(<name> SOURCES <files...> LIBS <targets...>)
# Tests run offscreen: no window shows, and no display is needed.
function(notamed_add_test name)
    cmake_parse_arguments(ARG "" "" "SOURCES;LIBS" ${ARGN})
    qt_add_executable(${name} ${ARG_SOURCES})
    target_link_libraries(${name} PRIVATE Qt6::Test ${ARG_LIBS})
    notamed_enable_warnings(${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

add_subdirectory(core)
add_subdirectory(data)
add_subdirectory(import)
add_subdirectory(print)
add_subdirectory(qml)
add_subdirectory(app)

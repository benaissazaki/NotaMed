# notamed-license: the vendor's tool for signing keys and licence keys. Never installed or
# shipped with the app.
qt_add_executable(notamed-license license_tool.cpp)
target_link_libraries(notamed-license PRIVATE notamed_core Qt6::Core)
target_compile_definitions(notamed-license PRIVATE NOTAMED_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
notamed_enable_warnings(notamed-license)

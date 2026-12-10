# cabinet-license: the vendor's tool for signing keys and licence keys. Never installed or
# shipped with the app.
qt_add_executable(cabinet-license license_tool.cpp)
target_link_libraries(cabinet-license PRIVATE cabinet_core Qt6::Core)
target_compile_definitions(cabinet-license PRIVATE CABINET_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
cabinet_enable_warnings(cabinet-license)

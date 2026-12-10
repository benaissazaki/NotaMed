qt_add_library(cabinet_theme STATIC)

set_source_files_properties(Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(cabinet_theme
    URI Cabinet.Theme
    VERSION 1.0
    QML_FILES
        Theme.qml
)

# Fonts come from cabinet_fonts (resources/), shared with the PDF renderer.
set(cabinet_resources "${PROJECT_SOURCE_DIR}/resources")
qt_add_resources(cabinet_theme "theme_images"
    PREFIX "/images"
    BASE "${cabinet_resources}/images"
    FILES
        "${cabinet_resources}/images/zellige-star.svg"
        "${cabinet_resources}/images/app-mark.svg"
        "${cabinet_resources}/images/app-mark-small.svg"
)

target_link_libraries(cabinet_theme PRIVATE Qt6::Quick PUBLIC cabinet_fonts)

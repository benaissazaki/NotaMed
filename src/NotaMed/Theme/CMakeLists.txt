qt_add_library(notamed_theme STATIC)

set_source_files_properties(Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(notamed_theme
    URI NotaMed.Theme
    VERSION 1.0
    QML_FILES
        Theme.qml
)

# Fonts come from notamed_fonts (resources/), shared with the PDF renderer.
set(notamed_resources "${PROJECT_SOURCE_DIR}/resources")
qt_add_resources(notamed_theme "theme_images"
    PREFIX "/images"
    BASE "${notamed_resources}/images"
    FILES
        "${notamed_resources}/images/zellige-star.svg"
        "${notamed_resources}/images/app-mark.svg"
        "${notamed_resources}/images/app-mark-small.svg"
)

target_link_libraries(notamed_theme PRIVATE Qt6::Quick PUBLIC notamed_fonts)

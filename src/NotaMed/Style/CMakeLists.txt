# Custom Qt Quick Controls style. Controls not redefined here fall back to Basic.
# Add a control here when the app first needs it.
qt_add_library(notamed_style STATIC)

qt_add_qml_module(notamed_style
    URI NotaMed.Style
    VERSION 1.0
    IMPORTS
        QtQuick.Controls.Basic
    QML_FILES
        Button.qml
        CheckBox.qml
        ComboBox.qml
        FieldBackground.qml
        ItemDelegate.qml
        TextArea.qml
        TextField.qml
)

target_link_libraries(notamed_style PRIVATE Qt6::Quick Qt6::QuickControls2 notamed_theme)

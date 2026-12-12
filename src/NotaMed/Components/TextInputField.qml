import QtQuick
import QtQuick.Controls
import NotaMed.Style

// Styled text field with an error state.
TextField {
    id: root

    property bool error: false

    background: FieldBackground {
        target: root
        hovered: root.hovered
        error: root.error
    }
}

import QtQuick
import QtQuick.Controls
import Cabinet.Style

// Styled multi-line field with an error state. Emits `edited` when the user changes
// the text (not when a binding updates it).
TextArea {
    id: root

    property bool error: false
    property string value

    signal edited(string text)

    text: value
    onTextChanged: {
        if (text !== value)
            edited(text)
    }

    background: FieldBackground {
        target: root
        hovered: root.hovered
        error: root.error
        implicitHeight: 88
    }
}

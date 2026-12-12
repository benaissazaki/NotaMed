import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// A whole number from `from` to `to`. Shows `value`, and reports each valid edit with
// `edited`. Left out of range, it goes back to `value`. In a FormField, set
// `stretchContent: false` to keep it narrow.
TextInputField {
    id: root

    property int value
    property int from: 0
    property int to: 100

    signal edited(int number)

    width: 120
    text: value
    error: !acceptableInput
    validator: IntValidator { bottom: root.from; top: root.to }
    onTextEdited: {
        if (acceptableInput)
            root.edited(parseInt(text))
    }
    // (editingFinished never comes while the text is out of range.)
    onActiveFocusChanged: {
        if (!activeFocus && !acceptableInput)
            text = Qt.binding(() => root.value)
    }
}

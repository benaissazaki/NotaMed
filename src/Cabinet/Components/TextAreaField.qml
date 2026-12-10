import QtQuick
import QtQuick.Controls
import Cabinet.Style

// Styled multi-line field with an error state. Emits `edited` when the user changes
// the text (not when a binding updates it). Enter starts a new line; Tab leaves the field.
TextArea {
    id: root

    property bool error: false
    property string value

    signal edited(string text)

    text: value
    // Tab moves to the next field, as in every other field, rather than typing a tab.
    Keys.onTabPressed: nextItemInFocusChain(true)?.forceActiveFocus(Qt.TabFocusReason)
    Keys.onBacktabPressed: nextItemInFocusChain(false)?.forceActiveFocus(Qt.BacktabFocusReason)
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

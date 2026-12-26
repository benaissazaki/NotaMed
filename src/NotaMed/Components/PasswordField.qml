import QtQuick
import NotaMed.Theme

// A text field that hides what is typed, with a link to show it.
TextInputField {
    id: root

    property bool shown: false

    echoMode: shown ? TextInput.Normal : TextInput.Password
    inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
    rightPadding: toggle.width + 2 * Theme.spacing.md

    // Typing replaces what is there: hidden, it cannot be corrected.
    onActiveFocusChanged: {
        if (activeFocus)
            selectAll()
    }

    // Empties it, and hides what comes next.
    function reset() {
        clear()
        shown = false
    }

    LinkButton {
        id: toggle
        anchors.right: parent.right
        anchors.rightMargin: Theme.spacing.md
        anchors.verticalCenter: parent.verticalCenter
        // Tab goes from field to field.
        focusPolicy: Qt.NoFocus
        text: root.shown ? qsTr("Hide") : qsTr("Show")
        onClicked: root.shown = !root.shown
    }
}

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import NotaMed.Theme
import NotaMed.Components
import NotaMed.App

// A medication name, with the matching medications of the list suggested below it as it
// is typed. ↓ ↑ choose a suggestion, Enter or a click takes it, Esc hides them. A name
// that is not in the list is kept as typed (it is added to the list when saved).
TextInputField {
    id: root

    // The name typed is already a medication of the list.
    property bool known: false
    // How wide the suggestions are: the names are often longer than the field.
    property real suggestionsWidth: width
    // The field is too narrow for the name.
    readonly property bool cut: contentWidth > width - leftPadding - rightPadding

    // The user took a suggestion: set the name to it.
    signal picked(string name)

    // Hidden by Esc or a pick until the next keystroke.
    property bool dismissed: false

    readonly property var suggestions: source.item

    function pick(row) {
        const suggestion = list.itemAtIndex(row) as ItemDelegate
        if (!suggestion)
            return
        const name = suggestion.text
        root.dismissed = true
        root.picked(name)
    }

    // Enter on a chosen suggestion takes it; otherwise the field emits `accepted`.
    function takeSuggestion(event) {
        if (popup.visible && list.currentIndex >= 0)
            root.pick(list.currentIndex)
        else
            event.accepted = false
    }

    // Left, a long name shows its start, not its end; back in it, typing goes on at the end.
    function placeCursor() {
        cursorPosition = activeFocus ? length : 0
    }

    onTextEdited: dismissed = false
    onTextChanged: {
        if (!activeFocus)
            placeCursor()
    }
    onActiveFocusChanged: {
        placeCursor()
        dismissed = false
        list.currentIndex = -1
    }

    Keys.onDownPressed: (event) => {
        if (popup.visible)
            list.currentIndex = Math.min(list.currentIndex + 1, list.count - 1)
        else
            event.accepted = false
    }
    Keys.onUpPressed: (event) => {
        if (popup.visible && list.currentIndex >= 0)
            list.currentIndex -= 1
        else
            event.accepted = false
    }
    Keys.onReturnPressed: (event) => root.takeSuggestion(event)
    Keys.onEnterPressed: (event) => root.takeSuggestion(event)
    Keys.onEscapePressed: (event) => {
        if (popup.visible)
            root.dismissed = true
        else
            event.accepted = false
    }

    // The matching medications, searched only while the field has the focus.
    Loader {
        id: source
        active: root.activeFocus
        sourceComponent: MedicationListModel {
            search: root.text
        }
    }

    Popup {
        id: popup

        // Shown while typing, unless the only match is what is typed already.
        visible: root.activeFocus && !root.dismissed && root.text.trim().length > 0
                 && root.suggestions !== null && root.suggestions.count > 0
                 && !(root.known && root.suggestions.count === 1)
        y: root.height + Theme.spacing.xs
        width: root.suggestionsWidth
        height: Math.min(list.contentHeight, 6 * 40) + topPadding + bottomPadding
        padding: Theme.spacing.xs
        focus: false
        closePolicy: Popup.NoAutoClose

        background: Rectangle {
            radius: Theme.radius.md
            color: Theme.color.surface
            border.width: Theme.size.border
            border.color: Theme.color.borderStrong

            // Floating layer: the one place for a shadow.
            Rectangle {
                z: -1
                anchors.fill: parent
                anchors.topMargin: 4
                anchors.bottomMargin: -3
                radius: parent.radius
                color: Theme.color.shadow
                opacity: 0.45
            }
        }

        contentItem: ListView {
            id: list
            clip: true
            model: root.suggestions
            currentIndex: -1
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}

            delegate: ItemDelegate {
                id: suggestion

                required property int index
                required property string name

                width: ListView.view.width
                implicitHeight: 40
                text: name
                highlighted: list.currentIndex === index
                focusPolicy: Qt.NoFocus
                onClicked: root.pick(index)
            }
        }
    }
}

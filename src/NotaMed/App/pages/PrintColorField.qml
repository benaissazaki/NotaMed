pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import NotaMed.Theme
import NotaMed.Components

// The color prescriptions are printed in: a few that read well on paper, or any other.
Flow {
    id: root

    property string value // "#rrggbb"

    // Colors of the ink, not of the interface: the same in the dark theme.
    readonly property var choices: [
        { name: qsTr("Black"), value: "#000000" },
        { name: qsTr("Blue"), value: "#1d4e89" },
        { name: qsTr("Green"), value: "#1f6b45" },
        { name: qsTr("Burgundy"), value: "#8a1c2b" },
        { name: qsTr("Purple"), value: "#5b2a86" }
    ]
    readonly property bool custom: !choices.some(choice => choice.value === value)

    signal edited(string value)

    // The dialog keeps the color last tried in it, even when cancelled: start from the one in use.
    function chooseOther() {
        otherColor.selectedColor = value
        otherColor.open()
    }

    spacing: Theme.spacing.sm

    Repeater {
        model: root.choices

        delegate: Swatch {
            required property var modelData

            name: modelData.name
            ink: modelData.value
            selected: modelData.value === root.value
            onClicked: root.edited(modelData.value)
        }
    }

    Swatch {
        visible: root.custom
        name: qsTr("Another color")
        ink: root.value
        selected: true
        onClicked: root.chooseOther()
    }

    Button {
        text: qsTr("Another color…")
        onClicked: root.chooseOther()
    }

    ColorDialog {
        id: otherColor
        objectName: "otherColor"
        title: qsTr("Choose the color")
        onAccepted: root.edited(selectedColor.toString())
    }

    component Swatch: Rectangle {
        id: swatch

        property string name
        property color ink
        property bool selected: false

        signal clicked()

        implicitWidth: Theme.size.control
        implicitHeight: Theme.size.control
        radius: Theme.radius.pill
        color: "transparent"
        border.width: selected || activeFocus ? Theme.size.focusBorder : 0
        border.color: selected ? Theme.color.primary : Theme.color.borderStrong

        activeFocusOnTab: true
        Accessible.role: Accessible.RadioButton
        Accessible.name: name
        Accessible.checked: selected
        Accessible.onPressAction: clicked()
        Keys.onSpacePressed: clicked()
        Keys.onReturnPressed: clicked()

        ToolTip.text: name
        ToolTip.visible: mouse.containsMouse
        ToolTip.delay: 500

        Rectangle {
            anchors.fill: parent
            anchors.margins: Theme.spacing.xs + Theme.size.focusBorder
            radius: Theme.radius.pill
            color: swatch.ink
            border.width: Theme.size.border
            border.color: Theme.color.borderStrong
        }

        MouseArea {
            id: mouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: swatch.clicked()
        }
    }
}

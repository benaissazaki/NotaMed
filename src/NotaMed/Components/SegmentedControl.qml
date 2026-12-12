pragma ComponentBehavior: Bound

import QtQuick
import NotaMed.Theme

// Pill segmented control.
// model: [{ text, value, font? }]; `value` is the selected option's value.
Rectangle {
    id: root

    property var model: []
    property var value
    // On a hero surface: translucent track, light selection.
    property bool heroVariant: false
    // Space on each side of an option's text; smaller where room is short (sidebar).
    property int itemPadding: Theme.spacing.lg

    signal activated(var value)

    implicitWidth: row.implicitWidth + 2 * Theme.spacing.xs
    implicitHeight: Theme.size.controlCompact + 2 * Theme.spacing.xs
    radius: Theme.radius.pill
    color: heroVariant ? Qt.rgba(1, 1, 1, 0.14) : Theme.color.surfaceSubtle

    Row {
        id: row
        anchors.centerIn: parent
        spacing: Theme.spacing.xs

        Repeater {
            model: root.model

            delegate: AbstractButtonItem {
                required property var modelData

                text: modelData.text
                font: modelData.font ?? Theme.font.labelSmall
                selected: modelData.value === root.value
                heroVariant: root.heroVariant
                padding: root.itemPadding
                onClicked: root.activated(modelData.value)
            }
        }
    }

    component AbstractButtonItem: Rectangle {
        id: item

        property alias text: label.text
        property alias font: label.font
        property bool selected: false
        property bool heroVariant: false
        property int padding: Theme.spacing.lg

        signal clicked()

        implicitWidth: label.implicitWidth + 2 * padding
        implicitHeight: Theme.size.controlCompact
        radius: Theme.radius.pill
        color: selected ? (heroVariant ? Theme.color.sidebarSelected : Theme.color.sidebar)
             : mouse.containsMouse ? (heroVariant ? Qt.rgba(1, 1, 1, 0.12) : Theme.color.surfaceHover)
             : "transparent"

        Accessible.role: Accessible.RadioButton
        Accessible.name: label.text
        Accessible.checked: selected
        activeFocusOnTab: true
        Keys.onSpacePressed: clicked()
        Keys.onReturnPressed: clicked()

        Text {
            id: label
            anchors.centerIn: parent
            color: item.selected ? (item.heroVariant ? Theme.color.sidebarSelectedInk
                                                : Theme.color.sidebarInk)
                 : item.heroVariant ? Theme.color.heroInk : Theme.color.inkMuted
        }

        Rectangle {
            anchors.fill: parent
            anchors.margins: -2
            radius: Theme.radius.pill
            color: "transparent"
            border.width: Theme.size.focusBorder
            border.color: item.heroVariant ? Theme.color.heroInk : Theme.color.primary
            visible: item.activeFocus
        }

        MouseArea {
            id: mouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: item.clicked()
        }

        Behavior on color {
            ColorAnimation { duration: Theme.motion.fast }
        }
    }
}

import QtQuick
import NotaMed.Theme

// Shared background of text fields and combo boxes: border, focus ring and error state.
Item {
    id: root

    // The field this background belongs to.
    required property Item target
    property bool hovered: false
    property bool error: false

    implicitWidth: 200
    implicitHeight: Theme.size.control

    // Focus ring, outside the field.
    Rectangle {
        anchors.fill: parent
        anchors.margins: -Theme.size.focusRing
        radius: Theme.radius.md + Theme.size.focusRing
        color: "transparent"
        border.width: Theme.size.focusRing
        border.color: root.error ? Theme.status.danger.background : Theme.color.focusRing
        visible: root.target.activeFocus
    }

    Rectangle {
        anchors.fill: parent
        radius: Theme.radius.md
        color: root.target.enabled ? Theme.color.surface : Theme.color.surfaceSubtle
        border.width: root.target.activeFocus ? Theme.size.focusBorder : Theme.size.border
        border.color: root.error ? Theme.color.danger
                    : root.target.activeFocus ? Theme.color.primary
                    : root.hovered ? Theme.color.inkMuted
                    : Theme.color.borderStrong

        Behavior on border.color {
            ColorAnimation { duration: Theme.motion.fast }
        }
    }
}

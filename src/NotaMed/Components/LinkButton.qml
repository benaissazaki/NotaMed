import QtQuick
import QtQuick.Controls
import NotaMed.Theme

// Text-only action: no background ever; hover and press only change the text color.
// Keyboard focus underlines the text.
AbstractButton {
    id: control

    implicitWidth: label.implicitWidth + leftPadding + rightPadding
    implicitHeight: Math.max(label.implicitHeight + topPadding + bottomPadding, 32)
    padding: 0
    hoverEnabled: true
    font: Theme.font.label

    Accessible.role: Accessible.Link

    contentItem: Text {
        id: label
        text: control.text
        font.family: control.font.family
        font.pixelSize: control.font.pixelSize
        font.weight: control.font.weight
        font.underline: control.visualFocus
        color: !control.enabled ? Theme.color.inkDisabled
             : control.down ? Theme.color.ink
             : control.hovered ? Theme.color.primaryPressed
             : Theme.color.primary
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight

        Behavior on color {
            ColorAnimation { duration: Theme.motion.fast }
        }
    }

    background: null

    HoverHandler {
        cursorShape: Qt.PointingHandCursor
    }
}

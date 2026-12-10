import QtQuick
import QtQuick.Templates as T
import Cabinet.Theme

// Pill button.
//  - highlighted: primary (Casbah blue)
//  - flat: ghost (text only)
//  - default: secondary, colored by palette.button / palette.buttonText
T.Button {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding)

    leftPadding: flat ? Theme.spacing.lg : Theme.spacing.xl - 2
    rightPadding: leftPadding
    topPadding: Theme.spacing.sm
    bottomPadding: Theme.spacing.sm
    spacing: Theme.spacing.sm
    font: Theme.font.label

    icon.width: Theme.size.icon
    icon.height: Theme.size.icon
    icon.color: textColor

    readonly property color textColor: !enabled ? Theme.color.inkDisabled
                                     : highlighted ? Theme.color.primaryInk
                                     : flat ? Theme.color.primary
                                     : palette.buttonText

    contentItem: Text {
        text: control.text
        font: control.font
        color: control.textColor
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        implicitWidth: 96
        implicitHeight: Theme.size.control
        radius: Theme.radius.pill
        color: !control.enabled ? (control.flat ? "transparent" : Theme.color.border)
             : control.highlighted ? (control.down ? Theme.color.primaryPressed : Theme.color.primary)
             : control.flat ? (control.down || control.hovered ? Theme.color.primarySubtle : "transparent")
             : control.down || control.hovered ? Qt.darker(control.palette.button, 1.04)
             : control.palette.button
        border.width: control.highlighted || control.flat || !control.enabled ? 0 : Theme.size.border
        border.color: Theme.color.borderStrong

        // Keyboard focus ring.
        Rectangle {
            anchors.fill: parent
            anchors.margins: -Theme.size.focusRing
            radius: Theme.radius.pill
            color: "transparent"
            border.width: Theme.size.focusBorder
            border.color: Theme.color.primary
            visible: control.visualFocus
        }

        Behavior on color {
            ColorAnimation { duration: Theme.motion.fast }
        }
    }
}

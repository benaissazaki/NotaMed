import QtQuick
import QtQuick.Templates as T
import Cabinet.Theme

// List row, used in combo box popups and menus.
T.ItemDelegate {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding)

    leftPadding: Theme.spacing.md
    rightPadding: Theme.spacing.md
    topPadding: Theme.spacing.sm
    bottomPadding: Theme.spacing.sm
    font: Theme.font.body

    contentItem: Text {
        text: control.text
        font: control.font
        color: control.enabled ? Theme.color.ink : Theme.color.inkDisabled
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: Text.AlignLeft
    }

    background: Rectangle {
        implicitHeight: Theme.size.navItem
        radius: Theme.radius.sm
        color: control.highlighted ? Theme.color.primarySubtle
             : control.down || control.hovered ? Theme.color.surfaceHover
             : "transparent"
    }
}

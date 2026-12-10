import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Cabinet.Theme

// Sidebar navigation pill: icon, label and an optional "soon" tag.
AbstractButton {
    id: control

    property string iconName
    property bool selected: false
    property string tag

    implicitWidth: row.implicitWidth + leftPadding + rightPadding
    implicitHeight: Theme.size.navItem
    leftPadding: Theme.spacing.md + 2
    rightPadding: Theme.spacing.md + 2
    hoverEnabled: true
    checkable: false

    Accessible.role: Accessible.PageTab
    Accessible.selected: selected

    contentItem: RowLayout {
        id: row
        spacing: Theme.spacing.md - 2

        Icon {
            name: control.iconName
            color: control.selected ? Theme.color.sidebarSelectedInk : Theme.color.sidebarInk
        }
        Text {
            Layout.fillWidth: true
            text: control.text
            font: control.selected ? Theme.font.label : Theme.font.body
            color: control.selected ? Theme.color.sidebarSelectedInk : Theme.color.sidebarInk
            elide: Text.ElideRight
        }
        Text {
            visible: control.tag.length > 0
            text: control.tag
            font: Theme.font.caption
            color: control.selected ? Theme.color.sidebarSelectedInk : Theme.color.sidebarInkMuted
        }
    }

    background: Rectangle {
        radius: Theme.radius.pill
        color: control.selected ? Theme.color.sidebarSelected
             : control.hovered ? Qt.rgba(1, 1, 1, 0.06)
             : "transparent"
        border.width: control.visualFocus ? Theme.size.focusBorder : 0
        border.color: Theme.color.brass

        Behavior on color {
            ColorAnimation { duration: Theme.motion.fast }
        }
    }
}

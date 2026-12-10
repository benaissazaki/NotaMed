import QtQuick
import Cabinet.Theme

// Text field with a search icon at its start.
TextInputField {
    id: root

    readonly property int iconSpace: Theme.spacing.md + Theme.size.icon + Theme.spacing.sm + Theme.spacing.xxs

    leftPadding: Theme.rightToLeft ? Theme.spacing.md + 2 : iconSpace
    rightPadding: Theme.rightToLeft ? iconSpace : Theme.spacing.md + 2

    Icon {
        anchors.left: parent.left
        anchors.leftMargin: Theme.spacing.md
        anchors.verticalCenter: parent.verticalCenter
        name: "search"
        color: Theme.color.inkMuted
    }
}

import QtQuick
import QtQuick.Layouts
import NotaMed.Theme

// A warning across the top of the window, with an optional link to fix it.
Rectangle {
    id: root

    property string text
    // Empty: no link.
    property string actionText

    signal actionClicked()

    implicitHeight: row.implicitHeight + 2 * Theme.spacing.md
    color: Theme.status.warning.background

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.leftMargin: Theme.spacing.xl
        anchors.rightMargin: Theme.spacing.xl
        spacing: Theme.spacing.md

        Icon {
            name: "warning"
            color: Theme.status.warning.ink
        }
        Text {
            Layout.fillWidth: true
            text: root.text
            font: Theme.font.caption
            color: Theme.status.warning.ink
            wrapMode: Text.Wrap
        }
        LinkButton {
            visible: root.actionText.length > 0
            text: root.actionText
            onClicked: root.actionClicked()
        }
    }
}

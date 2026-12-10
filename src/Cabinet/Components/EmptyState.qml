import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Cabinet.Theme

// Placeholder for a list with nothing in it yet: icon, title, text, optional action.
ColumnLayout {
    id: root

    property string icon
    property string title
    property string text
    property string actionText

    signal actionClicked()

    spacing: Theme.spacing.sm

    Rectangle {
        Layout.alignment: Qt.AlignHCenter
        Layout.bottomMargin: Theme.spacing.xs
        implicitWidth: 52
        implicitHeight: 52
        radius: Theme.radius.pill
        color: Theme.color.primarySubtle

        Icon {
            anchors.centerIn: parent
            name: root.icon
            size: 24
            color: Theme.color.primary
        }
    }

    Text {
        Layout.fillWidth: true
        text: root.title
        font: Theme.font.heading
        color: Theme.color.ink
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
    }

    Text {
        Layout.fillWidth: true
        text: root.text
        font: Theme.font.body
        color: Theme.color.inkMuted
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
    }

    Button {
        Layout.alignment: Qt.AlignHCenter
        Layout.topMargin: Theme.spacing.md
        visible: root.actionText.length > 0
        text: root.actionText
        onClicked: root.actionClicked()
    }
}

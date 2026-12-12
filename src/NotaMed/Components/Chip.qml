import QtQuick
import QtQuick.Layouts
import NotaMed.Theme

// Removable pill showing a selected value.
Rectangle {
    id: root

    property alias text: label.text
    property string removeLabel: qsTr("Remove")

    signal removeClicked()

    implicitWidth: layout.implicitWidth + Theme.spacing.lg + Theme.spacing.xs
    implicitHeight: 36
    radius: Theme.radius.pill
    color: Theme.color.primarySubtle

    RowLayout {
        id: layout
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: Theme.spacing.lg
        anchors.rightMargin: Theme.spacing.xs
        spacing: Theme.spacing.sm

        Text {
            id: label
            Layout.fillWidth: true
            font: Theme.font.labelSmall
            color: Theme.status.info.ink
            elide: Text.ElideRight
        }

        Rectangle {
            implicitWidth: 28
            implicitHeight: 28
            radius: Theme.radius.pill
            color: removeMouse.containsMouse ? Qt.darker(Theme.color.primarySubtle, 1.08)
                                             : "transparent"
            activeFocusOnTab: true
            Accessible.role: Accessible.Button
            Accessible.name: root.removeLabel + " " + root.text
            Keys.onSpacePressed: root.removeClicked()

            Text {
                anchors.centerIn: parent
                text: "✕"
                font: Theme.font.caption
                color: Theme.status.info.ink
            }

            MouseArea {
                id: removeMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.removeClicked()
            }
        }
    }
}

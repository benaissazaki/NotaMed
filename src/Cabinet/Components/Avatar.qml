import QtQuick
import Cabinet.Theme

// Initials in a circle (people) or a rounded square (businesses).
Rectangle {
    id: root

    property string initials
    property bool square: false
    property real size: 40
    property bool highlighted: false

    implicitWidth: size
    implicitHeight: size
    radius: square ? size * 0.28 : size / 2
    color: highlighted ? Theme.color.primary : Theme.color.primarySubtle

    Text {
        anchors.centerIn: parent
        text: root.initials
        font.family: Theme.family.body
        font.pixelSize: Math.round(root.size * 0.36)
        font.weight: Font.DemiBold
        color: root.highlighted ? Theme.color.primaryInk : Theme.status.info.ink
    }
}

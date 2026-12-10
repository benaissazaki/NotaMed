import QtQuick
import Cabinet.Theme

// The blue hero surface with the zellige star in its end corner. One per screen.
Rectangle {
    id: root

    default property alias content: holder.data
    property int padding: Theme.spacing.xxl - 4
    property real starSize: 420

    radius: Theme.radius.xl
    color: Theme.color.hero
    clip: true

    ZelligeStar {
        width: root.starSize
        height: root.starSize
        x: root.LayoutMirroring.enabled ? -root.starSize * 0.22
                                        : root.width - root.starSize * 0.78
        y: -root.starSize * 0.22
    }

    Item {
        id: holder
        anchors.fill: parent
        anchors.margins: root.padding
    }
}

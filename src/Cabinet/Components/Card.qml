import QtQuick
import Cabinet.Theme

// Surface card: hairline border, 24 px corners, padded content.
// Holds one content item; its implicit height sizes the card.
Rectangle {
    id: root

    default property alias content: holder.data
    property int padding: Theme.spacing.xl

    radius: Theme.radius.xl
    color: Theme.color.surface
    border.width: Theme.size.border
    border.color: Theme.color.border

    implicitHeight: (holder.children.length > 0 ? holder.children[0].implicitHeight : 0)
                    + 2 * padding

    Item {
        id: holder
        anchors.fill: parent
        anchors.margins: root.padding
    }
}

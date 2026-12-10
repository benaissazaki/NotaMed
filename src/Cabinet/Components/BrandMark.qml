import QtQuick
import Cabinet.Theme

// The Cabinet mark at `size` pixels: the simplified drawing at 32 px and below.
Item {
    id: root

    property int size: Theme.size.control

    implicitWidth: size
    implicitHeight: size
    Accessible.ignored: true

    Image {
        anchors.fill: parent
        source: root.size <= 32 ? Theme.asset.markSmall : Theme.asset.mark
        // Rendered at twice its size for high-density screens.
        sourceSize: Qt.size(2 * root.size, 2 * root.size)
        fillMode: Image.PreserveAspectFit
        smooth: true
    }
}

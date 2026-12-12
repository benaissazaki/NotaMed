import QtQuick
import QtQuick.Layouts
import NotaMed.Theme

// Label, input, and a helper or error line below it.
ColumnLayout {
    id: root

    property string label
    property string helper
    property string error
    property bool optional: false
    // Content as wide as the field; false keeps the content's own width (a short number).
    property bool stretchContent: true

    default property alias content: holder.data

    spacing: Theme.spacing.sm - 2

    Text {
        Layout.fillWidth: true
        text: root.optional ? qsTr("%1 · optional").arg(root.label) : root.label
        // Follow the UI direction whatever the script of the text.
        horizontalAlignment: Text.AlignLeft
        font: Theme.font.labelSmall
        color: Theme.color.ink
        elide: Text.ElideRight
    }

    Item {
        id: holder
        Layout.fillWidth: true
        implicitHeight: childrenRect.height
        onChildrenChanged: {
            if (!root.stretchContent)
                return
            for (let i = 0; i < children.length; ++i)
                children[i].width = Qt.binding(() => holder.width)
        }
    }

    Text {
        Layout.fillWidth: true
        text: root.error || root.helper
        horizontalAlignment: Text.AlignLeft
        visible: text.length > 0
        font: Theme.font.caption
        color: root.error ? Theme.color.danger : Theme.color.inkMuted
        wrapMode: Text.Wrap
    }
}

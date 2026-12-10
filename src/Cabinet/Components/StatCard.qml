import QtQuick
import QtQuick.Layouts
import Cabinet.Theme

// Card with a label, an amount and a caption.
Card {
    id: root

    property string label
    property real amount: 0
    property string caption
    property color captionColor: Theme.color.inkMuted

    padding: Theme.spacing.xl - 4

    ColumnLayout {
        width: parent.width
        spacing: Theme.spacing.xs

        Text {
            Layout.fillWidth: true
            text: root.label
            font: Theme.font.labelSmall
            color: Theme.color.inkMuted
            elide: Text.ElideRight
        }
        AmountText {
            Layout.fillWidth: true
            amount: root.amount
            showCentimes: false
            font: Theme.font.figureLarge
        }
        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            text: root.caption
            font: Theme.font.caption
            color: root.captionColor
            elide: Text.ElideRight
        }
    }
}

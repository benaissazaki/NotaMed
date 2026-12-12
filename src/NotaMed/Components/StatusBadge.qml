import QtQuick
import QtQuick.Layouts
import NotaMed.Theme

// Pill with a colored dot. tone: "success", "warning", "danger", "neutral" or "info".
Rectangle {
    id: root

    property alias text: label.text
    property string tone: "neutral"

    readonly property var colors: Theme.status[tone] ?? Theme.status.neutral

    implicitWidth: row.implicitWidth + 2 * Theme.spacing.md
    implicitHeight: Theme.size.badge
    radius: Theme.radius.pill
    color: colors.background

    RowLayout {
        id: row
        anchors.centerIn: parent
        spacing: Theme.spacing.sm - 2

        Rectangle {
            implicitWidth: 6
            implicitHeight: 6
            radius: 3
            color: root.colors.dot
        }
        Text {
            id: label
            font: Theme.font.caption
            color: root.colors.ink
        }
    }
}

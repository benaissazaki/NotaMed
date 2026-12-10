pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Cabinet.Theme

// Vertical list of steps for a hero side panel: done, current, upcoming.
ColumnLayout {
    id: root

    // [{ title, subtitle }]
    property var steps: []
    property int current: 0

    spacing: Theme.spacing.xl

    Repeater {
        model: root.steps

        delegate: RowLayout {
            id: step

            required property var modelData
            required property int index

            readonly property bool done: index < root.current
            readonly property bool active: index === root.current

            Layout.fillWidth: true
            spacing: Theme.spacing.lg

            Rectangle {
                Layout.alignment: Qt.AlignTop
                implicitWidth: 32
                implicitHeight: 32
                radius: Theme.radius.pill
                color: step.active ? Theme.color.heroInk
                     : step.done ? Theme.color.brass
                     : "transparent"
                border.width: step.active || step.done ? 0 : 1
                border.color: Theme.color.heroInkMuted

                Text {
                    anchors.centerIn: parent
                    visible: !step.done
                    text: step.index + 1
                    font: Theme.font.labelSmall
                    color: step.active ? Theme.color.hero : Theme.color.heroInkMuted
                }

                // Drawn, not a font glyph: Arabic fonts render "✓" like the digit ٧.
                Canvas {
                    anchors.centerIn: parent
                    width: 14
                    height: 14
                    visible: step.done
                    onPaint: {
                        const ctx = getContext("2d")
                        ctx.reset()
                        ctx.lineWidth = 2
                        ctx.lineCap = "round"
                        ctx.lineJoin = "round"
                        ctx.strokeStyle = Theme.color.sidebar
                        ctx.beginPath()
                        ctx.moveTo(2, 7.5)
                        ctx.lineTo(5.5, 11)
                        ctx.lineTo(12, 3.5)
                        ctx.stroke()
                    }
                }

                Behavior on color {
                    ColorAnimation { duration: Theme.motion.normal }
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Text {
                    Layout.fillWidth: true
                    text: step.modelData.title
                    font: Theme.font.heading
                    color: step.active ? Theme.color.heroInk : Theme.color.heroInkMuted
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    text: step.modelData.subtitle
                    font: Theme.font.caption
                    color: Theme.color.heroInkMuted
                    wrapMode: Text.Wrap
                    opacity: step.active ? 1 : 0.8
                }
            }
        }
    }
}

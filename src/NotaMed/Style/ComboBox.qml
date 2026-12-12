pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Templates as T
import NotaMed.Theme

T.ComboBox {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding,
                             implicitIndicatorHeight + topPadding + bottomPadding)

    leftPadding: Theme.spacing.md + 2 + (!mirrored ? 0 : indicator.width + spacing)
    rightPadding: Theme.spacing.md + 2 + (mirrored ? 0 : indicator.width + spacing)
    spacing: Theme.spacing.sm
    font: Theme.font.body

    delegate: ItemDelegate {
        required property var model
        required property int index

        width: ListView.view.width
        text: model[control.textRole]
        highlighted: control.highlightedIndex === index
        hoverEnabled: control.hoverEnabled
    }

    // Chevron; points up while the popup is open.
    indicator: Canvas {
        id: chevron

        readonly property color strokeColor: control.enabled ? Theme.color.inkMuted
                                                             : Theme.color.inkDisabled

        x: control.mirrored ? Theme.spacing.md + 2 : control.width - width - Theme.spacing.md - 2
        y: control.topPadding + (control.availableHeight - height) / 2
        width: 12
        height: 12
        rotation: control.popup.visible ? 180 : 0

        onStrokeColorChanged: requestPaint()
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.lineWidth = 1.6
            ctx.lineCap = "round"
            ctx.lineJoin = "round"
            ctx.strokeStyle = strokeColor
            ctx.beginPath()
            ctx.moveTo(1.5, 4)
            ctx.lineTo(6, 8.5)
            ctx.lineTo(10.5, 4)
            ctx.stroke()
        }

        Behavior on rotation {
            NumberAnimation { duration: Theme.motion.fast; easing.type: Theme.motion.easing }
        }
    }

    contentItem: Text {
        leftPadding: 0
        rightPadding: 0
        text: control.displayText
        font: control.font
        color: control.currentIndex < 0 && !control.editable ? Theme.color.inkMuted
             : control.enabled ? Theme.color.ink
             : Theme.color.inkDisabled
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: FieldBackground {
        target: control
        hovered: control.hovered
    }

    popup: T.Popup {
        y: control.height + Theme.spacing.xs
        width: control.width
        height: Math.min(contentItem.implicitHeight + topPadding + bottomPadding, 320)
        padding: Theme.spacing.xs
        topMargin: Theme.spacing.sm
        bottomMargin: Theme.spacing.sm

        contentItem: ListView {
            clip: true
            // Popups live in the window overlay, outside the mirrored page: mirror here too.
            LayoutMirroring.enabled: control.mirrored
            LayoutMirroring.childrenInherit: true
            implicitHeight: contentHeight
            model: control.delegateModel
            currentIndex: control.highlightedIndex
            highlightMoveDuration: 0
            boundsBehavior: Flickable.StopAtBounds

            T.ScrollIndicator.vertical: T.ScrollIndicator {
                contentItem: Rectangle {
                    implicitWidth: 3
                    radius: 2
                    color: Theme.color.borderStrong
                }
            }
        }

        background: Rectangle {
            radius: Theme.radius.lg
            color: Theme.color.surface
            border.width: Theme.size.border
            border.color: Theme.color.border

            // Soft drop shadow: floating layers are the only place for shadows.
            Rectangle {
                z: -1
                anchors.fill: parent
                anchors.topMargin: 6
                anchors.bottomMargin: -4
                anchors.leftMargin: 2
                anchors.rightMargin: 2
                radius: parent.radius
                color: Theme.color.shadow
                opacity: 0.45
            }
        }

        enter: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.motion.fast }
        }
    }
}

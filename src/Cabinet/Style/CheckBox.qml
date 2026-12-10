import QtQuick
import QtQuick.Shapes
import QtQuick.Templates as T
import Cabinet.Theme

T.CheckBox {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding,
                             implicitIndicatorHeight + topPadding + bottomPadding)

    padding: Theme.spacing.xs
    spacing: Theme.spacing.sm
    hoverEnabled: true
    font: Theme.font.label

    indicator: Rectangle {
        x: control.mirrored ? control.width - width - control.rightPadding : control.leftPadding
        y: control.topPadding + (control.availableHeight - height) / 2
        implicitWidth: 20
        implicitHeight: 20
        radius: Theme.radius.xs + 2
        color: control.checked ? Theme.color.primary : Theme.color.surface
        border.width: control.visualFocus ? Theme.size.focusBorder : Theme.size.border
        border.color: control.checked ? Theme.color.primary
                    : control.visualFocus || control.hovered ? Theme.color.primary
                    : Theme.color.borderStrong

        Shape {
            anchors.centerIn: parent
            width: 14
            height: 14
            visible: control.checked
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                scale: Qt.size(14 / 24, 14 / 24)
                strokeColor: Theme.color.primaryInk
                strokeWidth: 3
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin
                PathSvg { path: "M5 12.5l4.5 4.5L19 7.5" }
            }
        }
    }

    contentItem: Text {
        leftPadding: control.indicator && !control.mirrored ? control.indicator.width + control.spacing : 0
        rightPadding: control.indicator && control.mirrored ? control.indicator.width + control.spacing : 0
        text: control.text
        font: control.font
        color: control.enabled ? Theme.color.ink : Theme.color.inkDisabled
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }
}

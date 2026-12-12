import QtQuick
import QtQuick.Templates as T
import NotaMed.Theme

T.TextField {
    id: control

    implicitWidth: implicitBackgroundWidth + leftInset + rightInset
                   || Math.max(contentWidth, placeholder.implicitWidth) + leftPadding + rightPadding
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             contentHeight + topPadding + bottomPadding,
                             placeholder.implicitHeight + topPadding + bottomPadding)

    leftPadding: Theme.spacing.md + 2
    rightPadding: Theme.spacing.md + 2
    topPadding: Theme.spacing.sm
    bottomPadding: Theme.spacing.sm
    verticalAlignment: TextInput.AlignVCenter

    font: Theme.font.body
    color: enabled ? Theme.color.ink : Theme.color.inkDisabled
    selectionColor: Theme.color.primarySubtle
    selectedTextColor: Theme.color.ink
    placeholderTextColor: Theme.color.placeholder

    Text {
        id: placeholder
        x: control.leftPadding
        y: control.topPadding
        width: control.width - (control.leftPadding + control.rightPadding)
        height: control.height - (control.topPadding + control.bottomPadding)
        text: control.placeholderText
        font: control.font
        color: control.placeholderTextColor
        verticalAlignment: control.verticalAlignment
        horizontalAlignment: control.horizontalAlignment
        elide: Text.ElideRight
        visible: !control.length && !control.preeditText
                 && (!control.activeFocus || control.horizontalAlignment !== Qt.AlignHCenter)
    }

    background: FieldBackground {
        target: control
        hovered: control.hovered
    }
}

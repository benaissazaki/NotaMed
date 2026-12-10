import QtQuick
import QtQuick.Templates as T
import Cabinet.Theme

// Multi-line text field.
T.TextArea {
    id: control

    implicitWidth: Math.max(contentWidth + leftPadding + rightPadding,
                            implicitBackgroundWidth + leftInset + rightInset,
                            placeholder.implicitWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(contentHeight + topPadding + bottomPadding,
                             implicitBackgroundHeight + topInset + bottomInset,
                             placeholder.implicitHeight + topPadding + bottomPadding)

    leftPadding: Theme.spacing.md + 2
    rightPadding: Theme.spacing.md + 2
    topPadding: Theme.spacing.md - 2
    bottomPadding: Theme.spacing.md - 2

    font: Theme.font.body
    color: enabled ? Theme.color.ink : Theme.color.inkDisabled
    selectionColor: Theme.color.primarySubtle
    selectedTextColor: Theme.color.ink
    placeholderTextColor: Theme.color.placeholder
    wrapMode: TextEdit.Wrap

    Text {
        id: placeholder
        x: control.leftPadding
        y: control.topPadding
        width: control.width - (control.leftPadding + control.rightPadding)
        text: control.placeholderText
        font: control.font
        color: control.placeholderTextColor
        horizontalAlignment: control.horizontalAlignment
        wrapMode: Text.Wrap
        visible: !control.length && !control.preeditText
    }

    background: FieldBackground {
        target: control
        hovered: control.hovered
        implicitHeight: Theme.size.control * 2
    }
}

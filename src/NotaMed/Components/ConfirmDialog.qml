import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NotaMed.Theme

// Small modal question with a confirm and a cancel action, centered in the window. With an
// empty `cancelText`, a message with one button.
ModalPopup {
    id: dialog

    property string title
    property string text
    property string confirmText: qsTr("Confirm")
    property string cancelText: qsTr("Cancel")

    signal confirmed()

    maximumWidth: 420

    contentItem: ColumnLayout {
        spacing: Theme.spacing.lg
        LayoutMirroring.enabled: Theme.rightToLeft
        LayoutMirroring.childrenInherit: true

        Text {
            Layout.fillWidth: true
            text: dialog.title
            font: Theme.font.sectionTitle
            color: Theme.color.ink
            wrapMode: Text.Wrap
        }
        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            text: dialog.text
            font: Theme.font.body
            lineHeight: Theme.lineHeight.body
            color: Theme.color.inkMuted
            wrapMode: Text.Wrap
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: Theme.spacing.sm
            spacing: Theme.spacing.md

            Item { Layout.fillWidth: true }
            Button {
                visible: dialog.cancelText.length > 0
                text: dialog.cancelText
                onClicked: dialog.close()
            }
            Button {
                text: dialog.confirmText
                highlighted: true
                onClicked: {
                    dialog.close()
                    dialog.confirmed()
                }
            }
        }
    }
}

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NotaMed.Theme
import NotaMed.Components
import NotaMed.App

// Shows the recovery code, and encrypts the data once it has been kept. Cancelling changes
// nothing. Opened after EncryptionController.prepare().
ModalPopup {
    id: dialog

    required property EncryptionController encryption
    property bool printed: false

    maximumWidth: 560
    onAboutToShow: {
        kept.checked = false
        printed = false
    }
    onOpened: printButton.forceActiveFocus()
    onClosed: encryption.forget()

    contentItem: ColumnLayout {
        spacing: Theme.spacing.lg

        Text {
            Layout.fillWidth: true
            text: qsTr("Your recovery code")
            font: Theme.font.sectionTitle
            color: Theme.color.ink
            wrapMode: Text.Wrap
        }
        Text {
            Layout.fillWidth: true
            text: qsTr("If you forget your password, only this code can open your data and your backups. Print it, or write it down, and keep it away from the computer. It will not be shown again.")
            font: Theme.font.body
            lineHeight: Theme.lineHeight.body
            color: Theme.color.inkMuted
            wrapMode: Text.Wrap
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: codeText.implicitHeight + 2 * Theme.spacing.lg
            radius: Theme.radius.lg
            color: Theme.color.surfaceSubtle

            Text {
                id: codeText
                objectName: "recoveryCode"
                anchors.centerIn: parent
                width: parent.width - 2 * Theme.spacing.lg
                horizontalAlignment: Text.AlignHCenter
                text: dialog.encryption.recoveryCode
                font.family: Theme.family.sans
                font.pixelSize: 22
                font.weight: Font.DemiBold
                font.features: { "zero": 1, "tnum": 1 }
                color: Theme.color.ink
                wrapMode: Text.Wrap
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing.md

            Button {
                id: printButton
                text: qsTr("Print the code")
                onClicked: dialog.printed = dialog.encryption.printCode()
            }
            Text {
                Layout.fillWidth: true
                visible: dialog.printed
                text: qsTr("Sent to the printer. Check the sheet before going on.")
                font: Theme.font.caption
                color: Theme.color.inkMuted
                wrapMode: Text.Wrap
            }
        }

        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            text: dialog.encryption.error
            font: Theme.font.body
            color: Theme.color.danger
            wrapMode: Text.Wrap
        }

        CheckBox {
            id: kept
            objectName: "codeKept"
            text: qsTr("I have this code on paper")
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: Theme.spacing.sm
            spacing: Theme.spacing.md

            Item { Layout.fillWidth: true }
            Button {
                text: qsTr("Cancel")
                onClicked: dialog.close()
            }
            Button {
                text: qsTr("Protect my data")
                highlighted: true
                enabled: kept.checked
                onClicked: {
                    if (dialog.encryption.turnOn())
                        dialog.close()
                }
            }
        }
    }
}

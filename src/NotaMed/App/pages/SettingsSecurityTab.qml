import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NotaMed.Theme
import NotaMed.Components
import NotaMed.App

// Settings › Security: protecting the data and its backups with a password, and encrypting the
// backups made before.
ColumnLayout {
    id: root

    spacing: Theme.spacing.xl

    // What was just done, said until the tab is left.
    property string done

    EncryptionController {
        id: protection
        objectName: "encryption"
    }

    TurnOnEncryptionDialog {
        id: codeDialog
        encryption: protection
    }

    PasswordDialog {
        id: newPasswordDialog
        title: qsTr("Choose a password")
        text: qsTr("At least %1 characters. NotaMed will ask for it each time it opens.").arg(protection.minimumLength)
        labels: [qsTr("Password"), qsTr("The same password again")]
        confirmText: qsTr("Continue")
        error: protection.error
        onEdited: protection.clearError()
        onAboutToShow: protection.clearError()
        action: (values) => {
            if (!protection.prepare(values[0], values[1]))
                return false
            codeDialog.open()
            return true
        }
    }

    PasswordDialog {
        id: changeDialog
        title: qsTr("Change the password")
        text: qsTr("The recovery code stays the same. Backups made before today still open with the earlier password, or with the code.")
        labels: [qsTr("Current password"), qsTr("New password"), qsTr("The same password again")]
        confirmText: qsTr("Change")
        error: protection.error
        onEdited: protection.clearError()
        onAboutToShow: protection.clearError()
        action: (values) => {
            if (!protection.changePassword(values[0], values[1], values[2]))
                return false
            root.done = qsTr("The password was changed.")
            return true
        }
    }

    PasswordDialog {
        id: turnOffDialog
        title: qsTr("Remove the protection?")
        text: qsTr("Anyone who uses this computer or finds a new backup will be able to read your patients’ files. The backups already protected still need their password or the recovery code: keep both.")
        labels: [qsTr("Current password")]
        confirmText: qsTr("Remove")
        error: protection.error
        onEdited: protection.clearError()
        onAboutToShow: protection.clearError()
        action: (values) => {
            if (!protection.turnOff(values[0]))
                return false
            root.done = qsTr("The protection was removed.")
            return true
        }
    }

    Card {
        Layout.fillWidth: true

        ColumnLayout {
            width: parent.width
            spacing: Theme.spacing.lg

            Text {
                Layout.fillWidth: true
                text: protection.enabled ? qsTr("Your data is protected by a password")
                                         : qsTr("Your data is not protected by a password")
                font: Theme.font.heading
                color: Theme.color.ink
                wrapMode: Text.Wrap
            }

            Text {
                Layout.fillWidth: true
                text: protection.enabled
                      ? qsTr("NotaMed asks for it each time it opens. Without the password or the recovery code, nobody can read your data or your backups.")
                      : qsTr("With a password, nobody can read your data or your backups if the computer or the USB stick is stolen. NotaMed will ask for it each time it opens.")
                font: Theme.font.body
                color: Theme.color.inkMuted
                wrapMode: Text.Wrap
            }

            Button {
                visible: !protection.enabled
                text: qsTr("Protect with a password…")
                highlighted: true
                onClicked: {
                    root.done = ""
                    newPasswordDialog.open()
                }
            }

            RowLayout {
                visible: protection.enabled
                spacing: Theme.spacing.md

                Button {
                    text: qsTr("Change the password…")
                    onClicked: {
                        root.done = ""
                        changeDialog.open()
                    }
                }
                Button {
                    text: qsTr("Remove the protection…")
                    onClicked: {
                        root.done = ""
                        turnOffDialog.open()
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                visible: text.length > 0
                text: root.done
                font: Theme.font.body
                color: Theme.color.ink
                wrapMode: Text.Wrap
            }
        }
    }

    Text {
        Layout.fillWidth: true
        visible: protection.enabled && protection.foreignBackups > 0
        text: qsTr("%n readable backup(s) in the backup folder hold none of your patients, and may come from another computer. NotaMed leaves them as they are.", "", protection.foreignBackups)
        font: Theme.font.body
        color: Theme.color.inkMuted
        wrapMode: Text.Wrap
    }

    Card {
        Layout.fillWidth: true
        visible: protection.enabled && (protection.plainBackups > 0 || protection.encryptingBackups)

        ColumnLayout {
            width: parent.width
            spacing: Theme.spacing.lg

            Text {
                Layout.fillWidth: true
                text: protection.encryptingBackups
                      ? qsTr("Protecting the earlier backups: %n left…", "", protection.plainBackups)
                      : qsTr("%n earlier backup(s) can still be read without a password", "", protection.plainBackups)
                font: Theme.font.heading
                color: Theme.color.ink
                wrapMode: Text.Wrap
            }
            Text {
                Layout.fillWidth: true
                visible: !protection.encryptingBackups
                text: qsTr("They are in the backup folder or on this computer. Copies kept anywhere else are not counted here: delete them yourself.")
                font: Theme.font.body
                color: Theme.color.inkMuted
                wrapMode: Text.Wrap
            }
            Text {
                Layout.fillWidth: true
                visible: !protection.encryptingBackups && protection.failedBackups > 0
                text: qsTr("%n backup(s) could not be protected: damaged, or on a full or read-only USB stick.", "", protection.failedBackups)
                font: Theme.font.body
                color: Theme.color.danger
                wrapMode: Text.Wrap
            }
            Button {
                visible: !protection.encryptingBackups
                text: qsTr("Protect them too")
                highlighted: true
                onClicked: protection.encryptBackups()
            }
        }
    }
}

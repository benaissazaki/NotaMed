import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import NotaMed.Theme
import NotaMed.Components
import NotaMed.App

// Settings › Backups: where backups go, how the last one went (with a button to back up
// now), restoring one, how many are kept (saved as changed), and where the data is kept.
ColumnLayout {
    id: root

    // What the last restore did: {ok, text}.
    property var restoreResult: null

    spacing: Theme.spacing.xl

    BackupSettings {
        id: backupSettings
    }

    // Restoring: choose a file, see what it holds, confirm.
    FileDialog {
        id: restoreFileDialog
        objectName: "restoreFileDialog"
        title: qsTr("Choose the backup to restore")
        currentFolder: backupSettings.folderUrl
        nameFilters: [qsTr("NotaMed backups (*.notamed)")]
        onAccepted: root.preview(selectedFile)
    }

    // Shows what `file` holds, asking first for its password when it is not that of the data.
    function preview(file) {
        const preview = AppServices.backups.preview(file)
        if (preview.locked) {
            unlockDialog.file = file
            unlockDialog.open()
        } else if (preview.ok) {
            restoreDialog.file = file
            restoreDialog.text = preview.text
            restoreDialog.open()
        } else {
            refusedDialog.text = preview.text
            refusedDialog.open()
        }
    }

    PasswordDialog {
        id: unlockDialog
        objectName: "unlockDialog"
        property url file
        title: qsTr("This backup is protected")
        text: qsTr("Type the password it was made with, or its recovery code.")
        labels: [qsTr("Password or recovery code")]
        confirmText: qsTr("Continue")
        onAboutToShow: error = ""
        onEdited: error = ""
        action: (values) => {
            if (!AppServices.backups.unlock(file, values[0])) {
                error = qsTr("This is neither its password nor its recovery code.")
                return false
            }
            root.preview(file)
            return true
        }
    }

    ConfirmDialog {
        id: restoreDialog
        objectName: "restoreDialog"
        property url file
        title: qsTr("Restore this backup?")
        confirmText: qsTr("Restore")
        onConfirmed: root.restoreResult = AppServices.backups.restore(file)
    }

    ConfirmDialog {
        id: refusedDialog
        objectName: "refusedDialog"
        title: qsTr("This file cannot be restored")
        confirmText: qsTr("OK")
        cancelText: ""
    }

    Card {
        Layout.fillWidth: true

        ColumnLayout {
            width: parent.width
            spacing: Theme.spacing.lg

            Text {
                Layout.fillWidth: true
                text: qsTr("Every day, a copy of all your data is saved in this folder.")
                font: Theme.font.body
                color: Theme.color.inkMuted
                wrapMode: Text.Wrap
            }

            BackupFolderField {
                Layout.fillWidth: true
                settings: backupSettings
            }

            RowLayout {
                spacing: Theme.spacing.md

                Button {
                    id: backUpNow
                    objectName: "backUpNow"
                    // Says so for a moment once done: the time shown may not change.
                    property bool done: false
                    text: done ? qsTr("Backed up ✓") : qsTr("Back up now")
                    onClicked: done = AppServices.backups.backUpNow()

                    Timer {
                        running: backUpNow.done
                        interval: 2500
                        onTriggered: backUpNow.done = false
                    }
                }

                Button {
                    objectName: "restoreBackup"
                    text: qsTr("Restore a backup…")
                    onClicked: restoreFileDialog.open()
                }
            }

            Text {
                Layout.fillWidth: true
                visible: root.restoreResult !== null
                text: root.restoreResult?.text ?? ""
                font: Theme.font.body
                color: root.restoreResult?.ok ? Theme.color.ink : Theme.color.danger
                wrapMode: Text.Wrap
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: Theme.spacing.lg
                rowSpacing: Theme.spacing.lg

                FormField {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    label: qsTr("Latest backups kept")
                    error: daily.acceptableInput ? ""
                           : qsTr("Between 1 and %1.").arg(backupSettings.maxDaily)
                    stretchContent: false

                    NumberField {
                        id: daily
                        value: backupSettings.daily
                        from: 1
                        to: backupSettings.maxDaily
                        onEdited: (number) => backupSettings.daily = number
                    }
                }
                FormField {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    label: qsTr("Then one a month, for (months)")
                    error: months.acceptableInput ? ""
                           : qsTr("Between 0 and %1 months.").arg(backupSettings.maxMonths)
                    stretchContent: false

                    NumberField {
                        id: months
                        value: backupSettings.months
                        to: backupSettings.maxMonths
                        onEdited: (number) => backupSettings.months = number
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                text: qsTr("Older backups are deleted automatically. Saved automatically.")
                font: Theme.font.caption
                color: Theme.color.inkMuted
                wrapMode: Text.Wrap
            }
        }
    }

    Card {
        Layout.fillWidth: true

        FormField {
            width: parent.width
            label: qsTr("Your data")
            helper: qsTr("Everything stays on this computer, in this folder.")

            Text {
                text: AppServices.filesDirectory
                font: Theme.font.body
                color: Theme.color.ink
                wrapMode: Text.WrapAnywhere
            }
        }
    }
}

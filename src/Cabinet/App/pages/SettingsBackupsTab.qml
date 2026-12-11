import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import Cabinet.Theme
import Cabinet.Components
import Cabinet.App

// Settings › Backups: where backups go, how the last one went (with a button to back up
// now), restoring one, how many are kept (saved as changed), and where the data is kept.
ColumnLayout {
    id: root

    // What the last restore did: {ok, text}.
    property var restoreResult: null

    spacing: Theme.spacing.xl

    BackupSettings {
        id: settings
    }

    FolderDialog {
        id: folderDialog
        title: qsTr("Choose the backup folder")
        currentFolder: settings.folderUrl
        onAccepted: {
            settings.chooseFolder(selectedFolder)
            AppServices.backups.backUpNow() // at once: does the new folder work?
        }
    }

    // Restoring: choose a file, see what it holds, confirm.
    FileDialog {
        id: restoreFileDialog
        objectName: "restoreFileDialog"
        title: qsTr("Choose the backup to restore")
        currentFolder: settings.folderUrl
        nameFilters: [qsTr("Cabinet backups (*.cabinet)")]
        onAccepted: {
            const preview = AppServices.backups.preview(selectedFile)
            if (preview.ok) {
                restoreDialog.file = selectedFile
                restoreDialog.text = preview.text
                restoreDialog.open()
            } else {
                refusedDialog.text = preview.text
                refusedDialog.open()
            }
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

            FormField {
                Layout.fillWidth: true
                label: qsTr("Backup folder")
                helper: qsTr("A USB stick or another disk is safer: a copy on this computer is lost with it.")

                RowLayout {
                    spacing: Theme.spacing.md

                    Text {
                        Layout.fillWidth: true
                        text: settings.folder
                        font: Theme.font.body
                        color: Theme.color.ink
                        wrapMode: Text.WrapAnywhere
                    }
                    Button {
                        text: qsTr("Change…")
                        onClicked: folderDialog.open()
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                readonly property bool failed: AppServices.backups.error.length > 0
                text: failed ? AppServices.backups.error : AppServices.backups.lastBackupText
                font: Theme.font.body
                color: failed ? Theme.color.danger : Theme.color.ink
                wrapMode: Text.Wrap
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
                    enabled: !AppServices.license.readOnly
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
                           : qsTr("Between 1 and %1.").arg(settings.maxDaily)
                    stretchContent: false

                    NumberField {
                        id: daily
                        value: settings.daily
                        from: 1
                        to: settings.maxDaily
                        onEdited: (number) => settings.daily = number
                    }
                }
                FormField {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    label: qsTr("Then one a month, for (months)")
                    error: months.acceptableInput ? ""
                           : qsTr("Between 0 and %1 months.").arg(settings.maxMonths)
                    stretchContent: false

                    NumberField {
                        id: months
                        value: settings.months
                        to: settings.maxMonths
                        onEdited: (number) => settings.months = number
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

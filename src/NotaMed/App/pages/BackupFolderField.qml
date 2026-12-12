import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import NotaMed.Theme
import NotaMed.Components
import NotaMed.App

// The backup folder, with a button to change it, and how the last backup went.
ColumnLayout {
    id: root

    required property BackupSettings settings

    spacing: Theme.spacing.lg

    function choose(folder) {
        settings.chooseFolder(folder)
        AppServices.backups.backUpNow() // at once: does the new folder work?
    }

    FolderDialog {
        id: folderDialog
        title: qsTr("Choose the backup folder")
        currentFolder: root.settings.folderUrl
        onAccepted: root.choose(selectedFolder)
    }

    FormField {
        Layout.fillWidth: true
        label: qsTr("Backup folder")
        helper: qsTr("A USB stick or another disk is safer: a copy on this computer is lost with it.")

        RowLayout {
            spacing: Theme.spacing.md

            Text {
                Layout.fillWidth: true
                text: root.settings.folder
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
}

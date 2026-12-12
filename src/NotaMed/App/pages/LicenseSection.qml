pragma ComponentBehavior: Bound

import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import NotaMed.Theme
import NotaMed.Components
import NotaMed.App

// The licence: its state, a key to paste or open, and this computer's code to send to the
// vendor for a key tied to it.
ColumnLayout {
    id: root

    readonly property var license: AppServices.license
    readonly property bool valid: license.status === "valid"
    property string message: ""

    spacing: Theme.spacing.lg

    function describe(status) {
        switch (status) {
        case "valid": return qsTr("Active")
        case "missing": return qsTr("No licence: read-only")
        case "expired": return qsTr("Expired: read-only")
        case "wrongMachine": return qsTr("For another computer: read-only")
        case "wrongProduct": return qsTr("For another application: read-only")
        default: return qsTr("Not valid: read-only")
        }
    }

    function refusal(status) {
        switch (status) {
        case "expired": return qsTr("This key has expired.")
        case "wrongMachine": return qsTr("This key is for another computer. Send the vendor the code below.")
        case "wrongProduct": return qsTr("This key is for another application.")
        case "cannotSave": return qsTr("The key could not be saved in the data folder.")
        default: return qsTr("This is not a valid licence key. Check it was copied whole.")
        }
    }

    function activated(ok) {
        root.message = ok ? "" : root.refusal(root.license.lastStatus())
        if (ok)
            keyField.value = ""
        return ok
    }

    // Activates the key typed, if any. False when it is refused.
    function activateTyped() {
        return keyField.text.trim().length === 0 || activated(license.activate(keyField.text))
    }

    FileDialog {
        id: keyFile
        title: qsTr("Open a licence key")
        fileMode: FileDialog.OpenFile
        nameFilters: [qsTr("Licence keys (*.lic *.key *.txt)"), qsTr("All files (*)")]
        currentFolder: StandardPaths.writableLocation(StandardPaths.DownloadLocation)
        onAccepted: root.activated(root.license.activateFile(selectedFile))
    }

    // Copies through a hidden text input: QML reaches the clipboard only that way.
    TextInput {
        id: clipboard
        visible: false
    }

    RowLayout {
        spacing: Theme.spacing.md
        StatusBadge {
            tone: root.valid && !root.license.endingSoon ? "success" : "warning"
            text: root.license.endingSoon ? root.license.endingText
                                          : root.describe(root.license.status)
        }
    }

    // What the licence says.
    GridLayout {
        Layout.fillWidth: true
        visible: root.valid
        columns: 2
        columnSpacing: Theme.spacing.lg
        rowSpacing: Theme.spacing.xs

        Text { text: qsTr("Licensed to"); font: Theme.font.labelSmall; color: Theme.color.inkMuted }
        Text { Layout.fillWidth: true; text: root.license.licensee; font: Theme.font.label; color: Theme.color.ink; elide: Text.ElideRight }
        Text { visible: root.license.edition.length > 0; text: qsTr("Edition"); font: Theme.font.labelSmall; color: Theme.color.inkMuted }
        Text { visible: root.license.edition.length > 0; text: root.license.edition; font: Theme.font.body; color: Theme.color.ink }
        Text { text: qsTr("Valid until"); font: Theme.font.labelSmall; color: Theme.color.inkMuted }
        Text {
            text: isNaN(root.license.expires.getTime()) ? qsTr("No end date")
                  : root.license.expires.toLocaleDateString(LanguageManager.locale, Locale.LongFormat)
            font: Theme.font.body
            color: Theme.color.ink
        }
    }

    // Saved as changed, like the other settings.
    FormField {
        Layout.fillWidth: true
        visible: root.valid && !isNaN(root.license.expires.getTime())
        label: qsTr("Warn me before it ends (days)")
        error: warnDays.acceptableInput ? ""
               : qsTr("Between %1 and %2.").arg(root.license.minWarnDays).arg(root.license.maxWarnDays)
        stretchContent: false

        NumberField {
            id: warnDays
            objectName: "warnDays"
            value: root.license.warnDays
            from: root.license.minWarnDays
            to: root.license.maxWarnDays
            onEdited: (number) => root.license.warnDays = number
        }
    }

    FormField {
        Layout.fillWidth: true
        label: root.valid ? qsTr("Replace the key") : qsTr("Licence key")
        error: root.message

        TextAreaField {
            id: keyField
            objectName: "licenceKey"
            placeholderText: qsTr("Paste the key you received (it starts with LIC1.)")
            error: root.message.length > 0
            onEdited: (text) => { keyField.value = text; root.message = "" }
        }
    }

    RowLayout {
        spacing: Theme.spacing.md
        Button {
            text: qsTr("Activate")
            highlighted: true
            enabled: keyField.text.trim().length > 0
            onClicked: root.activateTyped()
        }
        Button {
            text: qsTr("Open a key file…")
            onClicked: keyFile.open()
        }
        Item { Layout.fillWidth: true }
        LinkButton {
            visible: root.valid
            text: qsTr("Remove the licence")
            onClicked: root.license.remove()
        }
    }

    // This computer's code.
    FormField {
        Layout.fillWidth: true
        label: qsTr("This computer's code")
        helper: qsTr("For a key tied to this computer, send this code to the vendor.")

        RowLayout {
            spacing: Theme.spacing.md
            Text {
                // Read left to right in every language.
                text: String.fromCharCode(0x2066) + root.license.machineCode + String.fromCharCode(0x2069)
                font.family: Theme.family.body
                font.pixelSize: Theme.font.body.pixelSize
                font.letterSpacing: 1
                color: Theme.color.ink
            }
            LinkButton {
                text: qsTr("Copy")
                onClicked: {
                    clipboard.text = root.license.machineCode
                    clipboard.selectAll()
                    clipboard.copy()
                    text = qsTr("Copied")
                }
            }
            Item { Layout.fillWidth: true }
        }
    }
}

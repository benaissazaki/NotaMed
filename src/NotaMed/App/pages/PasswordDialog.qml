pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NotaMed.Theme
import NotaMed.Components

// Asks for one to three passwords, as `labels` names them. `action` is given what was typed, and
// says whether it is done: the dialog closes, or stays with `error`.
ModalPopup {
    id: dialog

    property string title
    property string text
    property string confirmText
    property list<string> labels
    property string error
    property var action: (values) => true

    // Typed again after an error.
    signal edited()

    function submit() {
        const values = []
        for (let i = 0; i < fields.count; ++i)
            values.push((fields.itemAt(i) as PasswordRow).value)
        if (action(values))
            close()
        else
            focusField(0)
    }

    function focusField(index) {
        const row = fields.itemAt(index) as PasswordRow
        if (row)
            row.focusField()
    }

    maximumWidth: 480
    onOpened: focusField(0)
    // Nothing typed stays in memory longer than needed.
    onClosed: {
        for (let i = 0; i < fields.count; ++i)
            (fields.itemAt(i) as PasswordRow).reset()
    }

    component PasswordRow: FormField {
        id: row

        required property string modelData
        readonly property alias value: field.text

        signal typed()

        function focusField() {
            field.forceActiveFocus()
            field.selectAll()
        }
        function reset() {
            field.reset()
        }

        label: modelData

        PasswordField {
            id: field
            onTextEdited: row.typed()
            onAccepted: dialog.submit()
        }
    }

    contentItem: ColumnLayout {
        spacing: Theme.spacing.lg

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

        Repeater {
            id: fields
            model: dialog.labels

            delegate: PasswordRow {
                Layout.fillWidth: true
                onTyped: dialog.edited()
            }
        }

        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            text: dialog.error
            font: Theme.font.body
            color: Theme.color.danger
            wrapMode: Text.Wrap
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: Theme.spacing.sm
            spacing: Theme.spacing.md

            Item { Layout.fillWidth: true }
            Button {
                text: qsTr("Cancel")
                Keys.onReturnPressed: clicked()
                Keys.onEnterPressed: clicked()
                onClicked: dialog.close()
            }
            Button {
                text: dialog.confirmText
                highlighted: true
                Keys.onReturnPressed: clicked()
                Keys.onEnterPressed: clicked()
                onClicked: dialog.submit()
            }
        }
    }
}

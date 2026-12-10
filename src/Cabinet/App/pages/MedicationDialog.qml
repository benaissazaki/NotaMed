pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Cabinet.Theme
import Cabinet.Components
import Cabinet.App

// Adds, renames or deletes one medication. Enter saves, Esc cancels. Deleting asks for
// confirmation in the dialog itself, never in a second window.
ModalPopup {
    id: dialog

    property bool readOnly: false
    property bool confirmingDelete: false

    // Opens on the medication `id`, or on a new one named `name`.
    function openFor(id, name) {
        if (id.length > 0)
            form.load(id)
        else
            form.startNew()
        if (name)
            form.name = name.trim()
        confirmingDelete = false
        open()
    }

    maximumWidth: 480
    onOpened: {
        nameField.forceActiveFocus()
        nameField.selectAll()
    }

    MedicationFormController {
        id: form
        onSaved: dialog.close()
        onRemoved: dialog.close()
    }

    contentItem: ColumnLayout {
        spacing: Theme.spacing.lg

        Text {
            Layout.fillWidth: true
            text: form.isNew ? qsTr("New medication") : qsTr("Edit the medication")
            font: Theme.font.sectionTitle
            color: Theme.color.ink
            wrapMode: Text.Wrap
        }

        FormField {
            Layout.fillWidth: true
            label: qsTr("Name")
            helper: qsTr("For example: Doliprane 1000 mg")
            error: form.errors.name ?? ""
            enabled: !dialog.readOnly && !dialog.confirmingDelete

            TextInputField {
                id: nameField
                text: form.name
                error: (form.errors.name ?? "").length > 0
                onTextEdited: {
                    form.name = text
                    form.clearError("name")
                }
                // Enter saves a change, or just closes when there is none.
                onAccepted: {
                    if (form.modified)
                        form.save()
                    else
                        dialog.close()
                }
            }
        }

        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            text: form.errors.form ?? ""
            font: Theme.font.body
            color: Theme.color.danger
            wrapMode: Text.Wrap
        }

        // Actions
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: Theme.spacing.sm
            visible: !dialog.confirmingDelete
            spacing: Theme.spacing.md

            LinkButton {
                visible: !form.isNew
                enabled: !dialog.readOnly
                text: qsTr("Delete…")
                onClicked: dialog.confirmingDelete = true
            }
            Item { Layout.fillWidth: true }
            Button {
                text: qsTr("Cancel")
                onClicked: dialog.close()
            }
            Button {
                text: qsTr("Save")
                highlighted: true
                enabled: form.modified && !dialog.readOnly
                onClicked: form.save()
            }
        }

        // Delete confirmation, in place of the actions.
        ColumnLayout {
            Layout.fillWidth: true
            Layout.topMargin: Theme.spacing.sm
            visible: dialog.confirmingDelete
            spacing: Theme.spacing.md

            Text {
                Layout.fillWidth: true
                text: qsTr("Delete “%1” from the list?").arg(form.name)
                font: Theme.font.heading
                color: Theme.color.ink
                wrapMode: Text.Wrap
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacing.md

                Item { Layout.fillWidth: true }
                Button {
                    text: qsTr("Keep it")
                    onClicked: dialog.confirmingDelete = false
                }
                Button {
                    text: qsTr("Delete")
                    palette.button: Theme.color.danger
                    palette.buttonText: Theme.color.dangerInk
                    onClicked: form.remove()
                }
            }
        }
    }
}

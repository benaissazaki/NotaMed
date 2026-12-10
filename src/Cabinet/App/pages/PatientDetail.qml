pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Cabinet.Theme
import Cabinet.Components
import Cabinet.App

// A patient's file: identity, contact and the date they joined the practice.
ScrollView {
    id: root

    required property PatientFormController form
    property bool readOnly: false

    signal closeRequested()

    contentWidth: availableWidth
    clip: true

    // A new file starts in the last name; an existing one waits for a click. A form
    // emptied while hidden (file closed or deleted) takes no focus.
    Connections {
        target: root.form
        function onLoaded() {
            if (root.form.isNew && root.visible)
                lastNameField.forceActiveFocus()
        }
    }

    ConfirmDialog {
        id: deleteDialog
        title: qsTr("Delete this patient?")
        text: qsTr("The file of %1 will be deleted for good. This cannot be undone.")
              .arg(root.form.lastName.toLocaleUpperCase() + " " + root.form.firstName)
        confirmText: qsTr("Delete")
        onConfirmed: root.form.remove()
    }

    ColumnLayout {
        width: Math.min(760, root.availableWidth - 2 * Theme.spacing.page)
        x: (root.availableWidth - width) / 2
        spacing: Theme.spacing.xl

        Item { Layout.preferredHeight: Theme.spacing.md }

        // Title and actions
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing.md

            Text {
                Layout.fillWidth: true
                text: root.form.isNew ? qsTr("New patient")
                      : root.form.lastName.toLocaleUpperCase() + " " + root.form.firstName
                font: Theme.font.title
                color: Theme.color.ink
                elide: Text.ElideRight
            }
            Button {
                text: qsTr("Close")
                flat: true
                onClicked: root.closeRequested()
                ToolTip.visible: hovered
                ToolTip.delay: 600
                ToolTip.text: qsTr("Shortcut: Esc")
            }
            Button {
                text: qsTr("Save")
                highlighted: true
                enabled: root.form.modified && !root.readOnly
                onClicked: root.form.save()
                ToolTip.visible: hovered
                ToolTip.delay: 600
                ToolTip.text: qsTr("Shortcut: Ctrl+S")
            }
        }

        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            text: root.form.errors.form ?? ""
            font: Theme.font.body
            color: Theme.color.danger
            wrapMode: Text.Wrap
        }

        Card {
            Layout.fillWidth: true

            GridLayout {
                width: parent.width
                columns: 2
                columnSpacing: Theme.spacing.lg
                rowSpacing: Theme.spacing.lg
                enabled: !root.readOnly

                FormField {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    Layout.preferredWidth: 1
                    label: qsTr("Last name")
                    error: root.form.errors.lastName ?? ""

                    TextInputField {
                        id: lastNameField
                        text: root.form.lastName
                        error: (root.form.errors.lastName ?? "").length > 0
                        onTextEdited: {
                            root.form.lastName = text
                            root.form.clearError("lastName")
                        }
                    }
                }

                FormField {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    Layout.preferredWidth: 1
                    label: qsTr("First name")
                    error: root.form.errors.firstName ?? ""

                    TextInputField {
                        text: root.form.firstName
                        error: (root.form.errors.firstName ?? "").length > 0
                        onTextEdited: {
                            root.form.firstName = text
                            root.form.clearError("firstName")
                        }
                    }
                }

                FormField {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    Layout.preferredWidth: 1
                    label: qsTr("Birth date")
                    optional: true
                    error: root.form.errors.birthDate ?? ""
                    helper: root.form.age >= 0 ? qsTr("%n year(s) old", "", root.form.age) : ""

                    DateField {
                        text: root.form.birthDate
                        error: (root.form.errors.birthDate ?? "").length > 0
                        onEdited: (text) => {
                            root.form.birthDate = text
                            root.form.clearError("birthDate")
                        }
                    }
                }

                FormField {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    Layout.preferredWidth: 1
                    label: qsTr("Phone")
                    optional: true
                    error: root.form.errors.phone ?? ""

                    TextInputField {
                        text: root.form.phone
                        inputMethodHints: Qt.ImhDialableCharactersOnly
                        error: (root.form.errors.phone ?? "").length > 0
                        onTextEdited: {
                            root.form.phone = text
                            root.form.clearError("phone")
                        }
                    }
                }

                FormField {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    Layout.columnSpan: 2
                    label: qsTr("Address")
                    optional: true

                    TextAreaField {
                        value: root.form.address
                        onEdited: (text) => root.form.address = text
                    }
                }

                FormField {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignTop
                    Layout.preferredWidth: 1
                    label: qsTr("Registered on")
                    helper: qsTr("The day the patient joined the practice.")
                    error: root.form.errors.insertionDate ?? ""

                    DateField {
                        text: root.form.insertionDate
                        error: (root.form.errors.insertionDate ?? "").length > 0
                        onEdited: (text) => {
                            root.form.insertionDate = text
                            root.form.clearError("insertionDate")
                        }
                    }
                }

                Item { Layout.fillWidth: true; Layout.preferredWidth: 1 }
            }
        }

        // Deleting is kept apart from saving, at the bottom.
        RowLayout {
            Layout.fillWidth: true
            visible: !root.form.isNew

            Item { Layout.fillWidth: true }
            LinkButton {
                text: qsTr("Delete this patient…")
                enabled: !root.readOnly
                onClicked: deleteDialog.open()
            }
        }

        Item { Layout.preferredHeight: Theme.spacing.xl }
    }
}

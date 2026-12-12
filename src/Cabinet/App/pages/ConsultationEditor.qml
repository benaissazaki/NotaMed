pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Cabinet.Theme
import Cabinet.Components
import Cabinet.App

// One consultation of a patient: date, symptoms, diseases and the medications given.
// Saved from PatientFile's header.
// In the medication lines, Enter goes from the medication to its quantity, then to the
// next line (a new one after the last).
ScrollView {
    id: root

    required property ConsultationFormController form
    property bool readOnly: false

    // « Imprimer l'ordonnance » (Ctrl+P): with medications, and only once saved, so the
    // paper and the file always agree.
    readonly property bool canPrint: form.hasMedications && !form.isNew && !form.modified
    signal printRequested()

    contentWidth: availableWidth
    clip: true

    // The medication field of line `row`, once the line exists.
    function focusLine(row) {
        Qt.callLater(() => {
            const line = lines.itemAt(row) as ConsultationLine
            if (line)
                line.focusMedication()
        })
    }

    // A new consultation starts in the symptoms; an existing one waits for a click.
    Connections {
        target: root.form
        function onLoaded() {
            if (root.form.isNew && root.visible)
                symptomsField.forceActiveFocus()
        }
    }

    ConfirmDialog {
        id: deleteDialog
        title: qsTr("Delete this consultation?")
        text: qsTr("The consultation of %1 will be deleted for good. This cannot be undone.")
              .arg(root.form.date)
        confirmText: qsTr("Delete")
        onConfirmed: root.form.remove()
    }

    ColumnLayout {
        width: Math.min(760, root.availableWidth - 2 * Theme.spacing.page)
        x: (root.availableWidth - width) / 2
        spacing: Theme.spacing.xl

        Item { Layout.preferredHeight: Theme.spacing.xs }

        Text {
            Layout.fillWidth: true
            text: root.form.isNew ? qsTr("New consultation")
                  : qsTr("Consultation of %1").arg(root.form.date)
            font: Theme.font.sectionTitle
            color: Theme.color.ink
            elide: Text.ElideRight
        }

        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            text: root.form.errors.form ?? ""
            font: Theme.font.body
            color: Theme.color.danger
            wrapMode: Text.Wrap
        }

        // Date, symptoms and diseases
        Card {
            Layout.fillWidth: true

            ColumnLayout {
                width: parent.width
                spacing: Theme.spacing.lg
                enabled: !root.readOnly

                FormField {
                    Layout.preferredWidth: (parent.width - Theme.spacing.lg) / 2
                    label: qsTr("Date")
                    error: root.form.errors.date ?? ""

                    DateField {
                        text: root.form.date
                        error: (root.form.errors.date ?? "").length > 0
                        onEdited: (text) => {
                            root.form.date = text
                            root.form.clearError("date")
                        }
                    }
                }

                FormField {
                    Layout.fillWidth: true
                    label: qsTr("Symptoms")
                    optional: true

                    TextAreaField {
                        id: symptomsField
                        value: root.form.symptoms
                        onEdited: (text) => root.form.symptoms = text
                    }
                }

                FormField {
                    Layout.fillWidth: true
                    label: qsTr("Diseases")
                    optional: true

                    TextAreaField {
                        value: root.form.diseases
                        onEdited: (text) => root.form.diseases = text
                    }
                }
            }
        }

        // Medications
        Card {
            Layout.fillWidth: true

            ColumnLayout {
                width: parent.width
                spacing: Theme.spacing.md

                Text {
                    text: qsTr("Medications")
                    font: Theme.font.sectionTitle
                    color: Theme.color.ink
                }

                // Column headings
                RowLayout {
                    Layout.fillWidth: true
                    visible: lines.count > 0
                    spacing: Theme.spacing.md

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Medication")
                        font: Theme.font.labelSmall
                        color: Theme.color.ink
                    }
                    Text {
                        Layout.preferredWidth: 220
                        text: qsTr("Quantity")
                        font: Theme.font.labelSmall
                        color: Theme.color.ink
                    }
                    Item { Layout.preferredWidth: Theme.size.control }
                }

                Repeater {
                    id: lines
                    model: root.form.lines

                    delegate: ConsultationLine {
                        Layout.fillWidth: true
                        enabled: !root.readOnly
                        form: root.form
                        // Enter in the quantity: on to the next line, a new one after the last.
                        onNextRequested: {
                            if (index === lines.count - 1)
                                root.form.addLine()
                            root.focusLine(index + 1)
                        }
                    }
                }

                Text {
                    Layout.fillWidth: true
                    visible: text.length > 0
                    text: root.form.errors.lines ?? ""
                    font: Theme.font.caption
                    color: Theme.color.danger
                    wrapMode: Text.Wrap
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: Theme.spacing.md

                    Button {
                        text: qsTr("Add a medication")
                        flat: true
                        enabled: !root.readOnly
                        onClicked: {
                            root.form.addLine()
                            root.focusLine(lines.count - 1)
                        }
                    }
                    Item { Layout.fillWidth: true }
                    // Printing reads only: allowed without a licence too.
                    Button {
                        text: qsTr("Print the prescription")
                        enabled: root.canPrint
                        onClicked: root.printRequested()
                        ToolTip.visible: hovered
                        ToolTip.delay: 600
                        ToolTip.text: qsTr("Shortcut: Ctrl+P")
                    }
                }

                // Why printing is disabled.
                Text {
                    Layout.fillWidth: true
                    visible: !root.canPrint && !root.readOnly
                    text: root.form.hasMedications ? qsTr("Save first to print.")
                                                   : qsTr("Add a medication to print.")
                    horizontalAlignment: Text.AlignRight
                    font: Theme.font.caption
                    color: Theme.color.inkMuted
                }
            }
        }

        // Deleting is kept apart from saving, at the bottom.
        RowLayout {
            Layout.fillWidth: true
            visible: !root.form.isNew

            Item { Layout.fillWidth: true }
            LinkButton {
                text: qsTr("Delete this consultation…")
                enabled: !root.readOnly
                onClicked: deleteDialog.open()
            }
        }

        Item { Layout.preferredHeight: Theme.spacing.xl }
    }
}

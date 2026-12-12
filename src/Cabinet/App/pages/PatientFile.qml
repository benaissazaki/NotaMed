pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Cabinet.Theme
import Cabinet.Components
import Cabinet.App

// A patient's file, in two tabs: « Dossier » (identity and contact) and « Consultations »,
// where a consultation opens in place of the list. The name and the tabs stay at the top,
// with the actions of the tab shown at their right. Ctrl+Tab switches tabs; the work in
// a tab stays as it is while the other is shown. Ctrl+P prints the open consultation's
// prescription.
ColumnLayout {
    id: root

    required property PatientFormController patient
    required property ConsultationFormController consultation
    property bool readOnly: false

    // The tab chosen. A new patient has no consultations yet: only their file shows.
    property bool consultationsTab: false
    readonly property bool showingConsultations: consultationsTab && !patient.isNew
    // A consultation is open in the Consultations tab, in place of the list.
    property bool consultationOpen: false
    readonly property bool showingConsultation: showingConsultations && consultationOpen
    // Something to save in the tab shown.
    readonly property bool canSave: !readOnly
        && (showingConsultation ? consultation.modified
                                : !showingConsultations && patient.modified)

    // The tab shown is stored as it is: the Save button says so.
    readonly property bool saved: !readOnly
        && (showingConsultation ? !consultation.isNew && !consultation.modified
                                : !patient.isNew && !patient.modified)

    // The open consultation's prescription: with medications, and only once saved, so the
    // paper and the file always agree. Printing reads only: allowed without a licence too.
    readonly property bool canPrint: showingConsultation && consultation.hasMedications
                                     && !consultation.isNew && !consultation.modified

    signal closeRequested()

    // Shows a consultation of the patient; "" for a new one.
    function openConsultation(id) {
        root.consultationsTab = true
        root.consultationOpen = true
        if (id.length > 0)
            root.consultationOpen = root.consultation.load(id) // gone: stay on the list
        else
            root.consultation.startNew(root.patient.patientId)
    }

    // Back to the list of consultations, after asking when changes would be lost.
    function closeConsultation() {
        if (root.consultation.modified)
            discardDialog.open()
        else
            root.consultationOpen = false
    }

    function printPrescription() {
        prescriptionDialog.openFor(root.consultation.consultationId)
    }

    // What was saved stays open.
    function save() {
        if (root.showingConsultation)
            root.consultation.save()
        else if (!root.showingConsultations)
            root.patient.save()
    }

    spacing: 0

    Shortcut {
        sequences: [StandardKey.NextChild, StandardKey.PreviousChild]
        enabled: root.visible && !root.patient.isNew
        onActivated: root.consultationsTab = !root.consultationsTab
    }

    Shortcut {
        sequences: [StandardKey.Print]
        enabled: root.visible && root.canPrint
        onActivated: root.printPrescription()
    }

    PrescriptionDialog {
        id: prescriptionDialog
    }

    Connections {
        target: root.consultation
        // Back to the list, where it no longer shows.
        function onRemoved() { root.consultationOpen = false }
    }

    ConfirmDialog {
        id: discardDialog
        title: qsTr("Discard unsaved changes?")
        text: qsTr("The changes made to this consultation have not been saved.")
        confirmText: qsTr("Discard")
        cancelText: qsTr("Keep editing")
        onConfirmed: {
            root.consultation.discard()
            root.consultationOpen = false
        }
    }

    ConsultationListModel {
        id: consultations
        patientId: root.patient.patientId
    }

    Component {
        id: saveButton

        Button {
            objectName: "save"
            text: root.saved ? qsTr("Saved ✓") : qsTr("Save")
            highlighted: true
            enabled: root.canSave
            onClicked: root.save()
            ToolTip.visible: hovered
            ToolTip.delay: 600
            ToolTip.text: qsTr("Shortcut: Ctrl+S")
        }
    }

    // Name, tabs and actions
    Item {
        Layout.fillWidth: true
        implicitHeight: header.implicitHeight + Theme.spacing.lg + Theme.spacing.md

        ColumnLayout {
            id: header
            width: Math.min(760, parent.width - 2 * Theme.spacing.page)
            x: (parent.width - width) / 2
            y: Theme.spacing.lg
            spacing: Theme.spacing.md

            RowLayout {
                Layout.fillWidth: true
                spacing: Theme.spacing.md

                Text {
                    Layout.fillWidth: true
                    text: root.patient.isNew ? qsTr("New patient")
                          : root.patient.lastName.toLocaleUpperCase() + " " + root.patient.firstName
                    font: Theme.font.title
                    color: Theme.color.ink
                    elide: Text.ElideRight
                }
                // The one way out, as Esc: from a consultation to the list, else from the file.
                Button {
                    objectName: "wayOut"
                    text: root.showingConsultation ? qsTr("Back to consultations") : qsTr("Close")
                    flat: true
                    onClicked: {
                        if (root.showingConsultation) {
                            shield.start() // this button closes the file next
                            root.closeConsultation()
                        } else {
                            root.closeRequested()
                        }
                    }
                    ToolTip.visible: hovered
                    ToolTip.delay: 600
                    ToolTip.text: qsTr("Shortcut: Esc")
                }
                // A new patient has no tabs: their Save button comes up here.
                Loader {
                    active: root.patient.isNew
                    visible: active
                    sourceComponent: saveButton
                }
            }

            RowLayout {
                Layout.fillWidth: true
                visible: !root.patient.isNew
                spacing: Theme.spacing.md

                SegmentedControl {
                    objectName: "patientTabs"
                    visible: !root.patient.isNew
                    value: root.showingConsultations
                    model: [
                        { text: qsTr("File"), value: false, font: Theme.font.label },
                        // The count leaves its room to the buttons of an open consultation.
                        { text: consultations.count > 0 && !root.showingConsultation
                                ? qsTr("Consultations (%1)").arg(consultations.count)
                                : qsTr("Consultations"),
                          value: true, font: Theme.font.label }
                    ]
                    onActivated: (value) => root.consultationsTab = value
                    ToolTip.visible: hovered
                    ToolTip.delay: 600
                    ToolTip.text: qsTr("Shortcut: Ctrl+Tab")

                    HoverHandler { id: tabsHover }
                    readonly property bool hovered: tabsHover.hovered
                }
                Item {
                    Layout.fillWidth: true
                    implicitHeight: Theme.size.control
                }
                Button {
                    visible: root.showingConsultations && !root.consultationOpen
                    text: qsTr("New consultation")
                    highlighted: true
                    enabled: !root.readOnly
                    onClicked: root.openConsultation("")
                }
                // Around the button: a disabled one does not see the mouse, and that is when
                // it has something to explain.
                Item {
                    visible: root.showingConsultation
                    implicitWidth: printButton.implicitWidth
                    implicitHeight: printButton.implicitHeight

                    ToolTip.visible: printHover.hovered
                    ToolTip.delay: root.canPrint ? 600 : 0
                    ToolTip.text: root.canPrint ? qsTr("Print the prescription. Shortcut: Ctrl+P")
                                  : root.consultation.hasMedications ? qsTr("Save first to print.")
                                  : qsTr("Add a medication to print.")

                    HoverHandler { id: printHover }

                    Button {
                        id: printButton
                        objectName: "print"
                        text: qsTr("Print")
                        enabled: root.canPrint
                        onClicked: root.printPrescription()
                    }
                }
                Loader {
                    active: !root.patient.isNew && (!root.showingConsultations || root.consultationOpen)
                    visible: active
                    sourceComponent: saveButton
                }
            }
        }

        ClickShield {
            id: shield
            anchors.fill: parent
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: Theme.size.border
            color: Theme.color.divider
        }
    }

    // The tab shown
    PatientDetail {
        Layout.fillWidth: true
        Layout.fillHeight: true
        visible: !root.showingConsultations
        form: root.patient
        readOnly: root.readOnly
    }

    PatientConsultations {
        Layout.fillWidth: true
        Layout.fillHeight: true
        visible: root.showingConsultations && !root.consultationOpen
        model: consultations
        onOpenRequested: (id) => root.openConsultation(id)
    }

    ConsultationEditor {
        Layout.fillWidth: true
        Layout.fillHeight: true
        visible: root.showingConsultation
        form: root.consultation
        readOnly: root.readOnly
    }
}

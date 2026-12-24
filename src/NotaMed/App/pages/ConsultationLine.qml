pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NotaMed.Theme
import NotaMed.Components
import NotaMed.App

// One medication line of a consultation: the medication (suggested from the list), its
// quantity and duration, and a button to remove the line. A delegate of ConsultationFormController.lines.
ColumnLayout {
    id: root

    required property ConsultationFormController form
    required property int index
    required property string medicationName
    required property string quantity
    required property string duration
    required property bool known
    required property string error
    required property int quantityWidth
    required property int durationWidth

    // Enter in the duration.
    signal nextRequested()

    function focusMedication() {
        medicationField.forceActiveFocus()
    }

    spacing: Theme.spacing.xs

    RowLayout {
        Layout.fillWidth: true
        spacing: Theme.spacing.md

        MedicationField {
            id: medicationField
            Layout.fillWidth: true
            placeholderText: qsTr("Start typing a name")
            text: root.medicationName
            known: root.known
            suggestionsWidth: root.width
            error: root.error.length > 0
            onTextEdited: root.form.setMedicationName(root.index, text)
            onPicked: (name) => {
                root.form.setMedicationName(root.index, name)
                quantityField.forceActiveFocus()
            }
            onAccepted: quantityField.forceActiveFocus()
        }

        TextInputField {
            id: quantityField
            Layout.preferredWidth: root.quantityWidth
            placeholderText: qsTr("e.g. 2 tablets")
            text: root.quantity
            onTextEdited: root.form.setQuantity(root.index, text)
            onAccepted: durationField.forceActiveFocus()
        }

        TextInputField {
            id: durationField
            Layout.preferredWidth: root.durationWidth
            placeholderText: qsTr("e.g. 5 days")
            text: root.duration
            onTextEdited: root.form.setDuration(root.index, text)
            onAccepted: root.nextRequested()
        }

        Button {
            Layout.preferredWidth: Theme.size.control
            flat: true
            leftPadding: 0
            rightPadding: 0
            focusPolicy: Qt.NoFocus
            Accessible.name: qsTr("Remove this medication")
            onClicked: root.form.removeLine(root.index)
            ToolTip.visible: hovered
            ToolTip.delay: 600
            ToolTip.text: qsTr("Remove this medication")

            contentItem: Item {
                Icon {
                    anchors.centerIn: parent
                    name: "close"
                    color: Theme.color.inkMuted
                }
            }
        }
    }

    // The line's error, or, once the name is typed, a note that the medication will join
    // the list, or the whole name when the field cuts it.
    Text {
        Layout.fillWidth: true
        visible: text.length > 0
        text: root.error.length > 0 ? root.error
              : medicationField.activeFocus || root.medicationName.trim().length === 0 ? ""
              : !root.known ? qsTr("New: it will be added to the list of medications.")
              : medicationField.cut ? root.medicationName : ""
        font: Theme.font.caption
        color: root.error.length > 0 ? Theme.color.danger : Theme.color.inkMuted
        wrapMode: Text.Wrap
    }
}

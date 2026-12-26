import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NotaMed.Theme
import NotaMed.Components
import NotaMed.App

// Takes the official medications out of the list, or puts them back.
Card {
    id: root

    OfficialMedicationsController {
        id: official
        objectName: "officialMedications"
    }

    ConfirmDialog {
        id: removeDialog
        title: qsTr("Remove the official list?")
        text: qsTr("%n medication(s) will be removed.", "", official.unused) + " "
              + (official.prescribed > 0
                 ? qsTr("%n already prescribed will stay.", "", official.prescribed) + " " : "")
              + qsTr("Those you added or renamed stay. You can put the list back at any time.")
        confirmText: qsTr("Remove")
        onConfirmed: official.remove()
    }

    ColumnLayout {
        width: parent.width
        spacing: Theme.spacing.lg

        Text {
            Layout.fillWidth: true
            text: qsTr("Official list of medications")
            font: Theme.font.heading
            color: Theme.color.ink
            wrapMode: Text.Wrap
        }
        Text {
            Layout.fillWidth: true
            text: official.removed
                  ? qsTr("The official list was removed: NotaMed only suggests the medications you add or have prescribed.")
                  : qsTr("NotaMed suggests the medications registered in Algeria, besides yours.")
            font: Theme.font.body
            color: Theme.color.inkMuted
            wrapMode: Text.Wrap
        }
        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            text: official.error
            font: Theme.font.body
            color: Theme.color.danger
            wrapMode: Text.Wrap
        }
        Button {
            text: official.removed ? qsTr("Put the official list back")
                                   : qsTr("Remove the official list…")
            onClicked: {
                if (official.removed)
                    official.restore()
                else
                    removeDialog.open()
            }
        }
    }
}

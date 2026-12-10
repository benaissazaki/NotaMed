pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Cabinet.Theme
import Cabinet.Components
import Cabinet.App

// Patients: the list (with search) beside the selected patient's file.
// Shortcuts: Ctrl+F search, Ctrl+N new patient, Ctrl+S save, Esc close the file (or clear
// the search). In the search, Enter opens the first patient found and Down enters the list.
MasterDetailPage {
    id: page

    readonly property bool readOnly: AppServices.license.readOnly

    // The list stays beside the file from the default window size.
    wideWidth: 900
    hasUnsavedChanges: patientForm.modified
    discardText: qsTr("The changes made to this patient have not been saved.")
    emptyIcon: "clients"
    emptyTitle: qsTr("Select a patient")
    emptyText: qsTr("Or create a new one with the “New patient” button.")
    onLoadRequested: (id) => patientForm.load(id)
    onNewRequested: patientForm.startNew()
    onDiscardRequested: patientForm.discard()

    // Opens a patient's file, unless it is already open (which would reload it).
    function open(id) {
        if (id.length > 0 && id !== page.selectedId)
            page.select(id)
    }

    // Esc closes the file, or else clears the search.
    Keys.onEscapePressed: {
        if (page.showingDetail)
            page.closeDetail()
        else
            searchField.clear()
    }

    // The search is ready to type into whenever no file is open.
    Component.onCompleted: searchField.forceActiveFocus()
    onShowingDetailChanged: {
        if (!showingDetail)
            searchField.forceActiveFocus()
    }

    PatientListModel {
        id: patients
        search: searchField.text
    }

    PatientFormController {
        id: patientForm
        onSaved: (id) => page.showItem(id)
        onRemoved: page.showNothing()
    }

    Shortcut {
        sequences: [StandardKey.Find]
        onActivated: {
            searchField.forceActiveFocus()
            searchField.selectAll()
        }
    }
    Shortcut {
        sequences: [StandardKey.New]
        enabled: !page.readOnly
        onActivated: page.startNew()
    }
    Shortcut {
        sequences: [StandardKey.Save]
        enabled: page.showingDetail && patientForm.modified && !page.readOnly
        onActivated: patientForm.save()
    }

    // List panel
    Button {
        Layout.fillWidth: true
        text: qsTr("New patient")
        highlighted: true
        enabled: !page.readOnly
        onClicked: page.startNew()
        ToolTip.visible: hovered
        ToolTip.delay: 600
        ToolTip.text: qsTr("Shortcut: Ctrl+N")
    }

    SearchField {
        id: searchField
        Layout.fillWidth: true
        placeholderText: qsTr("Name, birth date or phone")
        // Enter opens the first patient found; Down goes into the list.
        onAccepted: page.open(patients.patientIdAt(0))
        Keys.onDownPressed: {
            list.currentIndex = 0
            list.forceActiveFocus()
        }
        ToolTip.visible: hovered && !activeFocus
        ToolTip.delay: 600
        ToolTip.text: qsTr("Shortcut: Ctrl+F")
    }

    Text {
        Layout.fillWidth: true
        visible: patients.count > 0
        text: searchField.text.trim().length > 0
              ? qsTr("%n patient(s) found", "", patients.count)
              : qsTr("%n patient(s)", "", patients.count)
        font: Theme.font.caption
        color: Theme.color.inkMuted
    }

    ListView {
        id: list
        Layout.fillWidth: true
        Layout.fillHeight: true
        visible: patients.count > 0
        clip: true
        model: patients
        reuseItems: true
        spacing: Theme.spacing.xxs
        currentIndex: -1
        keyNavigationWraps: false
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: ScrollBar {}

        Keys.onReturnPressed: page.open(patients.patientIdAt(currentIndex))
        Keys.onEnterPressed: page.open(patients.patientIdAt(currentIndex))
        Keys.onUpPressed: (event) => {
            if (currentIndex <= 0)
                searchField.forceActiveFocus()
            else
                event.accepted = false
        }

        delegate: ItemDelegate {
            id: row

            required property int index
            required property string patientId
            required property string lastName
            required property string firstName
            required property string birthDate
            required property int age

            width: ListView.view.width
            highlighted: page.selectedId === patientId
            focusPolicy: Qt.NoFocus
            onClicked: page.open(patientId)

            contentItem: ColumnLayout {
                spacing: Theme.spacing.xxs

                Text {
                    Layout.fillWidth: true
                    text: row.lastName.toLocaleUpperCase() + " " + row.firstName
                    font: Theme.font.label
                    color: Theme.color.ink
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    text: row.birthDate.length === 0 ? qsTr("Birth date unknown")
                          : qsTr("%1 · %n year(s)", "", row.age).arg(row.birthDate)
                    font: Theme.font.caption
                    color: Theme.color.inkMuted
                    elide: Text.ElideRight
                }
            }

            // Keyboard position in the list.
            Rectangle {
                anchors.fill: parent
                visible: list.activeFocus && list.currentIndex === row.index
                radius: Theme.radius.sm
                color: "transparent"
                border.width: Theme.size.focusBorder
                border.color: Theme.color.primary
            }
        }
    }

    // Fills the space the list would take, so the rows above stay in place.
    Item {
        Layout.fillWidth: true
        Layout.fillHeight: true
        visible: patients.count === 0

        EmptyState {
            anchors.top: parent.top
            anchors.topMargin: Theme.spacing.xxl
            width: parent.width
            icon: searchField.text.trim().length > 0 ? "search" : "clients"
            title: searchField.text.trim().length > 0 ? qsTr("No patient found")
                                                      : qsTr("No patients yet")
            text: searchField.text.trim().length > 0 ? qsTr("Check the spelling, or search by birth date or phone.")
                                                     : qsTr("Add the first one with “New patient”.")
        }
    }

    detail: PatientDetail {
        anchors.fill: parent
        form: patientForm
        readOnly: page.readOnly
        onCloseRequested: page.closeDetail()
    }
}

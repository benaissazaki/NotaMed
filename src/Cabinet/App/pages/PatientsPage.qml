pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Cabinet.Theme
import Cabinet.Components
import Cabinet.App

// Patients: the list (with search) beside the selected patient's file and consultations.
// Shortcuts: Ctrl+F search, Ctrl+N new patient, Ctrl+S save, Ctrl+Tab file/consultations,
// Esc close the consultation, then the file, then clear the search. In the search, Enter
// opens the first patient found and Down enters the list.
MasterDetailPage {
    id: page

    readonly property bool readOnly: AppServices.license.readOnly
    readonly property bool consultationChanged: patientFile.consultationOpen && consultationForm.modified

    // The list stays beside the file from the default window size.
    wideWidth: 910
    hasUnsavedChanges: patientForm.modified || consultationChanged
    discardText: !consultationChanged ? qsTr("The changes made to this patient have not been saved.")
                 : !patientForm.modified ? qsTr("The changes made to this consultation have not been saved.")
                 : qsTr("The changes made to this patient and to this consultation have not been saved.")
    emptyIcon: "clients"
    emptyTitle: qsTr("Select a patient")
    emptyText: qsTr("Or create a new one with the “New patient” button.")
    // Another patient opens on the same tab, the list of consultations rather than one.
    onLoadRequested: (id) => {
        patientFile.consultationOpen = false
        patientForm.load(id)
    }
    onNewRequested: {
        patientFile.consultationOpen = false
        patientFile.consultationsTab = false
        patientForm.startNew()
    }
    onDiscardRequested: {
        patientForm.discard()
        consultationForm.discard()
    }

    // Opens a patient's file, unless it is already open (which would reload it).
    function open(id) {
        if (id.length > 0 && id !== page.selectedId)
            page.select(id)
    }

    // Opens a patient's file on their consultations.
    function openConsultations(id) {
        page.open(id)
        patientFile.consultationsTab = true
    }

    // Esc closes the consultation, then the file, then clears the search.
    Keys.onEscapePressed: {
        if (page.showingDetail && patientFile.showingConsultation)
            patientFile.closeConsultation()
        else if (page.showingDetail)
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
        // Their consultations went with them, the open one too.
        onRemoved: {
            patientFile.consultationOpen = false
            page.showNothing()
        }
    }

    ConsultationFormController {
        id: consultationForm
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
        enabled: page.showingDetail && patientFile.canSave
        onActivated: patientFile.save()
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

    // The list: a card of rows, under alphabetical headings by last name.
    Rectangle {
        Layout.fillWidth: true
        Layout.fillHeight: true
        visible: patients.count > 0
        radius: Theme.radius.lg
        color: Theme.color.surface
        border.width: Theme.size.border
        border.color: Theme.color.border

        ListView {
            id: list
            anchors.fill: parent
            anchors.margins: Theme.size.border
            // Room for the card's rounded corners.
            topMargin: Theme.spacing.sm
            bottomMargin: Theme.spacing.sm
            clip: true
            model: patients
            reuseItems: true
            currentIndex: -1
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar {}

            section.property: "initial"
            section.delegate: Text {
                required property string section

                width: ListView.view.width
                leftPadding: Theme.spacing.lg
                topPadding: Theme.spacing.md
                bottomPadding: Theme.spacing.xs
                text: section
                font: Theme.font.overline
                color: Theme.color.primary
            }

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

                readonly property bool selected: page.selectedId === patientId
                readonly property bool current: list.activeFocus && list.currentIndex === index

                width: ListView.view.width
                implicitHeight: 64
                leftPadding: Theme.spacing.lg
                rightPadding: Theme.spacing.md
                focusPolicy: Qt.NoFocus
                hoverEnabled: true
                onClicked: page.open(patientId)

                contentItem: RowLayout {
                    spacing: Theme.spacing.md

                    Avatar {
                        initials: row.firstName.charAt(0).toLocaleUpperCase() + row.lastName.charAt(0).toLocaleUpperCase()
                        highlighted: row.selected
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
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
                    Icon {
                        name: "chevron"
                        color: row.selected || row.hovered || row.current ? Theme.color.primary
                                                                          : Theme.color.inkDisabled
                    }
                }

                background: Rectangle {
                    color: row.selected ? Theme.color.primarySubtle
                         : row.hovered || row.current ? Theme.color.surfaceHover
                         : "transparent"

                    // Separator between rows of the same letter.
                    Rectangle {
                        visible: row.ListView.nextSection === row.ListView.section
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.leftMargin: Theme.spacing.lg
                        anchors.bottom: parent.bottom
                        height: Theme.size.border
                        color: Theme.color.divider
                    }

                    // Keyboard position in the list.
                    Rectangle {
                        anchors.fill: parent
                        anchors.leftMargin: Theme.spacing.xs
                        anchors.rightMargin: Theme.spacing.xs
                        visible: row.current
                        radius: Theme.radius.sm
                        color: "transparent"
                        border.width: Theme.size.focusBorder
                        border.color: Theme.color.primary
                    }
                }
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

    detail: PatientFile {
        id: patientFile
        anchors.fill: parent
        patient: patientForm
        consultation: consultationForm
        readOnly: page.readOnly
        onCloseRequested: page.closeDetail()
    }
}

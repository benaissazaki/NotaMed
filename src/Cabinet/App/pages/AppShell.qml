pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Cabinet.Theme
import Cabinet.Components
import Cabinet.App

// Main layout once onboarding is done: sidebar navigation and the current section.
// Add a section: an entry in `sections`, a Component below and a line in the Loader.
Page {
    id: shell

    // A key of `sections`.
    property string section: "home"

    readonly property var sections: [
        { key: "home", icon: "home", title: qsTr("Home") },
        { key: "patients", icon: "clients", title: qsTr("Patients") },
        { key: "medications", icon: "medication", title: qsTr("Medications") },
        { key: "settings", icon: "settings", title: qsTr("Settings") }
    ]

    // The current section's page. Untyped on purpose: sections with a form expose
    // `hasUnsavedChanges` and `guarded(action)` (see MasterDetailPage), others have neither.
    readonly property var currentPage: content.item
    readonly property bool hasUnsavedChanges: currentPage?.hasUnsavedChanges ?? false

    // Runs `action` now, or once the current section agreed to drop its unsaved edits.
    function guarded(action) {
        if (hasUnsavedChanges)
            currentPage.guarded(action)
        else
            action()
    }

    function navigate(key) {
        if (key !== section)
            guarded(() => shell.section = key)
    }

    // Patients, on a new patient's empty file.
    function newPatient() {
        guarded(() => {
            shell.section = "patients"
            shell.currentPage.startNew()
        })
    }

    // Patients, on the consultations of the patient `id`.
    function openPatient(id) {
        guarded(() => {
            shell.section = "patients"
            shell.currentPage.openConsultations(id)
        })
    }

    // Settings, on `tab` (a key of SettingsPage.tabs).
    function openSettings(tab) {
        guarded(() => {
            shell.section = "settings"
            shell.currentPage.tab = tab
        })
    }

    function showsSettings(tab) {
        return section === "settings" && currentPage?.tab === tab
    }

    onSectionChanged: shield.start()

    background: Rectangle {
        color: Theme.color.background
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Sidebar {
            Layout.fillHeight: true
            Layout.preferredWidth: Theme.size.sidebar
            sections: shell.sections
            current: shell.section
            onNavigate: (key) => shell.navigate(key)
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // Without a valid licence: everything can be read, nothing changed.
            Banner {
                Layout.fillWidth: true
                visible: AppServices.license.readOnly
                text: AppServices.license.readOnlyText
                actionText: shell.showsSettings("licence") ? "" : qsTr("Enter a licence")
                onActionClicked: shell.openSettings("licence")
            }

            // The licence ends soon: said on the home page, then everywhere in the last days.
            Banner {
                Layout.fillWidth: true
                visible: AppServices.license.endingVerySoon
                         || (AppServices.license.endingSoon && shell.section === "home")
                text: AppServices.license.endingText
                actionText: shell.showsSettings("licence") ? "" : qsTr("Enter a licence")
                onActionClicked: shell.openSettings("licence")
            }

            // Backups have not reached their folder for a week.
            Banner {
                Layout.fillWidth: true
                visible: AppServices.backups.overdue
                text: AppServices.backups.overdueText
                actionText: shell.showsSettings("backups") ? "" : qsTr("View")
                onActionClicked: shell.openSettings("backups")
            }

            Loader {
                id: content
                Layout.fillWidth: true
                Layout.fillHeight: true
                sourceComponent: shell.section === "patients" ? patientsPage
                               : shell.section === "medications" ? medicationsPage
                               : shell.section === "settings" ? settingsPage
                               : homePage

                // A double-click in a section must not reach the one it opens.
                ClickShield {
                    id: shield
                    anchors.fill: parent
                    z: 1
                }
            }
        }
    }

    Component {
        id: homePage
        HomePage {
            onNewPatientRequested: shell.newPatient()
            onSearchRequested: shell.navigate("patients") // its search takes the focus
            onPatientRequested: (id) => shell.openPatient(id)
        }
    }

    Component {
        id: patientsPage
        PatientsPage {}
    }

    Component {
        id: medicationsPage
        MedicationsPage {}
    }

    Component {
        id: settingsPage
        SettingsPage {}
    }
}

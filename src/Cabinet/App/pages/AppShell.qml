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
    property string section: "patients"

    readonly property var sections: [
        { key: "patients", icon: "clients", title: qsTr("Patients") },
        { key: "medications", icon: "medication", title: qsTr("Medications") },
        { key: "dashboard", icon: "dashboard", title: qsTr("Dashboard") },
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
                text: qsTr("Read-only: no valid licence. Your data stays available to open, print and export.")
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
                               : dashboardPage
            }
        }
    }

    Component {
        id: dashboardPage
        DashboardPage {}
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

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
            Rectangle {
                Layout.fillWidth: true
                visible: AppServices.license.readOnly
                implicitHeight: banner.implicitHeight + 2 * Theme.spacing.md
                color: Theme.status.warning.background

                RowLayout {
                    id: banner
                    anchors.fill: parent
                    anchors.leftMargin: Theme.spacing.xl
                    anchors.rightMargin: Theme.spacing.xl
                    spacing: Theme.spacing.md
                    Icon {
                        name: "warning"
                        color: Theme.status.warning.ink
                    }
                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Read-only: no valid licence. Your data stays available to open, print and export.")
                        font: Theme.font.caption
                        color: Theme.status.warning.ink
                        wrapMode: Text.Wrap
                    }
                    LinkButton {
                        visible: shell.section !== "settings"
                        text: qsTr("Enter a licence")
                        onClicked: shell.navigate("settings")
                    }
                }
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

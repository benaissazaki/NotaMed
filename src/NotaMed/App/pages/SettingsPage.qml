import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NotaMed.Theme
import NotaMed.Components
import NotaMed.App

// Preferences, in tabs (Ctrl+Tab switches): prescriptions, backups, the licence when
// licensing is on, and support. Everything is saved as it is changed.
Page {
    id: page

    // The tab shown: a value of `tabs`.
    property string tab: "prescriptions"

    readonly property var tabs: [
        { text: qsTr("Prescriptions"), value: "prescriptions", font: Theme.font.label },
        { text: qsTr("Backups"), value: "backups", font: Theme.font.label }
    ].concat(AppServices.license.enabled
             ? [{ text: qsTr("Licence"), value: "licence", font: Theme.font.label }] : [],
             [{ text: qsTr("Support"), value: "support", font: Theme.font.label }])

    // Shows the next tab (`step` 1) or the previous one (-1), going round.
    function showNextTab(step) {
        const values = tabs.map(t => t.value)
        tab = values[(values.indexOf(tab) + step + values.length) % values.length]
    }

    background: Rectangle {
        color: Theme.color.background
    }

    Shortcut {
        sequences: [StandardKey.NextChild]
        enabled: page.visible
        onActivated: page.showNextTab(1)
    }

    Shortcut {
        sequences: [StandardKey.PreviousChild]
        enabled: page.visible
        onActivated: page.showNextTab(-1)
    }

    ScrollView {
        id: scroll
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            width: Math.min(760, scroll.availableWidth - 2 * Theme.spacing.page)
            x: (scroll.availableWidth - width) / 2
            spacing: Theme.spacing.xl

            Item { Layout.preferredHeight: Theme.spacing.lg }

            Text {
                text: qsTr("Settings")
                font: Theme.font.title
                color: Theme.color.ink
            }

            SegmentedControl {
                value: page.tab
                model: page.tabs
                onActivated: (value) => page.tab = value
                ToolTip.visible: hovered
                ToolTip.delay: 600
                ToolTip.text: qsTr("Shortcut: Ctrl+Tab")

                HoverHandler { id: tabsHover }
                readonly property bool hovered: tabsHover.hovered
            }

            Loader {
                Layout.fillWidth: true
                sourceComponent: page.tab === "backups" ? backupsTab
                               : page.tab === "licence" ? licenceTab
                               : page.tab === "support" ? supportTab
                               : prescriptionsTab
            }

            Item { Layout.preferredHeight: Theme.spacing.xl }
        }
    }

    Component {
        id: prescriptionsTab
        SettingsPrescriptionsTab {}
    }

    Component {
        id: backupsTab
        SettingsBackupsTab {}
    }

    Component {
        id: supportTab
        SettingsSupportTab {}
    }

    Component {
        id: licenceTab
        Card {
            LicenseSection {
                width: parent.width
            }
        }
    }
}

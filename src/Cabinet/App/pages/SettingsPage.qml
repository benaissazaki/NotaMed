import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Cabinet.Theme
import Cabinet.Components
import Cabinet.App

// Preferences: where the data is kept, and the licence.
Page {
    id: page

    background: Rectangle {
        color: Theme.color.background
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

            Card {
                Layout.fillWidth: true

                ColumnLayout {
                    width: parent.width
                    spacing: Theme.spacing.lg

                    FormField {
                        Layout.fillWidth: true
                        label: qsTr("Your data")
                        helper: qsTr("Everything stays on this computer, in this folder.")

                        Text {
                            text: AppServices.filesDirectory
                            font: Theme.font.body
                            color: Theme.color.ink
                            wrapMode: Text.WrapAnywhere
                        }
                    }
                }
            }

            Text {
                visible: AppServices.license.enabled
                text: qsTr("Licence")
                font: Theme.font.sectionTitle
                color: Theme.color.ink
            }

            Card {
                Layout.fillWidth: true
                visible: AppServices.license.enabled

                LicenseSection {
                    width: parent.width
                }
            }

            Item { Layout.preferredHeight: Theme.spacing.xl }
        }
    }
}

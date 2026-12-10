import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Cabinet.Theme
import Cabinet.Components

// Home: a greeting and the hero surface. Put the app's key figures here.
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
            x: Theme.spacing.page
            width: scroll.availableWidth - 2 * Theme.spacing.page
            spacing: Theme.spacing.xl

            Item { Layout.preferredHeight: Theme.spacing.xl }

            Text {
                Layout.fillWidth: true
                text: qsTr("Welcome to %1").arg(Theme.brand.name)
                font: Theme.font.display
                lineHeight: Theme.lineHeight.display
                color: Theme.color.ink
                wrapMode: Text.Wrap
            }

            HeroSurface {
                Layout.fillWidth: true
                Layout.preferredHeight: 220

                ColumnLayout {
                    anchors.fill: parent
                    spacing: Theme.spacing.md
                    Text {
                        text: qsTr("Start here")
                        font: Theme.font.labelSmall
                        color: Theme.color.heroInkMuted
                    }
                    Item { Layout.fillHeight: true }
                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Your first section goes in the sidebar. See docs/adding-a-section.md.")
                        font: Theme.font.sectionTitle
                        color: Theme.color.heroInk
                        wrapMode: Text.Wrap
                    }
                }
            }

            EmptyState {
                Layout.fillWidth: true
                icon: "dashboard"
                title: qsTr("Nothing here yet")
                text: qsTr("Key figures and recent items belong on this page.")
            }
        }
    }
}

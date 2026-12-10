pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Cabinet.Theme
import Cabinet.Components
import Cabinet.App

// Ink sidebar: brand, sections and the language.
Rectangle {
    id: root

    // [{ key, icon, title }]
    property var sections: []
    property string current

    signal navigate(string key)

    color: Theme.color.sidebar

    ColumnLayout {
        anchors.fill: parent
        anchors.topMargin: Theme.spacing.xl + 4
        anchors.bottomMargin: Theme.spacing.xl
        anchors.leftMargin: Theme.spacing.lg + 2
        anchors.rightMargin: Theme.spacing.lg + 2
        spacing: Theme.spacing.xxl

        RowLayout {
            Layout.leftMargin: Theme.spacing.sm
            spacing: Theme.spacing.md

            BrandMark {}
            ColumnLayout {
                spacing: 0
                Text {
                    text: Theme.brand.name
                    font: Theme.font.brand
                    color: Theme.color.sidebarInk
                }
                Text {
                    visible: text.length > 0
                    text: Theme.brand.secondName
                    font.family: Theme.family.arabicDisplay
                    font.pixelSize: 20
                    color: Theme.color.brass
                    Layout.topMargin: -Theme.spacing.xs
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing.xs

            Repeater {
                model: root.sections

                delegate: NavButton {
                    required property var modelData

                    Layout.fillWidth: true
                    text: modelData.title
                    iconName: modelData.icon
                    selected: root.current === modelData.key
                    onClicked: root.navigate(modelData.key)
                }
            }
        }

        Item { Layout.fillHeight: true }
    }
}

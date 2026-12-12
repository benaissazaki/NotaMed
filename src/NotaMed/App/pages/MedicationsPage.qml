pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NotaMed.Theme
import NotaMed.Components
import NotaMed.App

// The practice's medications: a searchable list; a click opens a medication to rename or
// delete it. Shortcuts: Ctrl+F search, Ctrl+N new medication, Esc clear the search. In the
// search, Enter opens the first medication found, or adds the one typed when none is.
Page {
    id: page

    readonly property bool readOnly: AppServices.license.readOnly
    readonly property string searchText: searchField.text.trim()

    function open(id) {
        if (id.length > 0)
            dialog.openFor(id, "")
    }

    // A new medication, named after the search when nothing was found.
    function startNew() {
        if (!page.readOnly)
            dialog.openFor("", medications.count === 0 ? page.searchText : "")
    }

    background: Rectangle {
        color: Theme.color.background
    }

    Keys.onEscapePressed: searchField.clear()
    Component.onCompleted: searchField.forceActiveFocus()

    MedicationListModel {
        id: medications
        search: searchField.text
    }

    MedicationDialog {
        id: dialog
        readOnly: page.readOnly
        onClosed: searchField.forceActiveFocus()
    }

    Shortcut {
        sequences: [StandardKey.Find]
        enabled: !dialog.visible
        onActivated: {
            searchField.forceActiveFocus()
            searchField.selectAll()
        }
    }
    Shortcut {
        sequences: [StandardKey.New]
        enabled: !dialog.visible && !page.readOnly
        onActivated: page.startNew()
    }

    ColumnLayout {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.topMargin: Theme.spacing.xl
        anchors.bottomMargin: Theme.spacing.xl
        width: Math.min(640, page.width - 2 * Theme.spacing.page)
        spacing: Theme.spacing.lg

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing.md

            Text {
                Layout.fillWidth: true
                text: qsTr("Medications")
                font: Theme.font.title
                color: Theme.color.ink
            }
            Button {
                text: qsTr("New medication")
                highlighted: true
                enabled: !page.readOnly
                onClicked: page.startNew()
                ToolTip.visible: hovered
                ToolTip.delay: 600
                ToolTip.text: qsTr("Shortcut: Ctrl+N")
            }
        }

        SearchField {
            id: searchField
            Layout.fillWidth: true
            placeholderText: qsTr("Search a medication")
            onAccepted: {
                if (medications.count > 0)
                    page.open(medications.medicationIdAt(0))
                else if (page.searchText.length > 0)
                    page.startNew()
            }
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
            visible: medications.count > 0
            text: page.searchText.length > 0
                  ? qsTr("%n medication(s) found", "", medications.count)
                  : qsTr("%n medication(s)", "", medications.count)
            font: Theme.font.caption
            color: Theme.color.inkMuted
        }

        // The list: a card of rows, under alphabetical headings.
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: medications.count > 0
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
                model: medications
                reuseItems: true
                currentIndex: -1
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}

                section.property: "initial"
                section.delegate: Text {
                    required property string section

                    width: ListView.view.width
                    leftPadding: Theme.spacing.xl
                    topPadding: Theme.spacing.md
                    bottomPadding: Theme.spacing.xs
                    text: section
                    font: Theme.font.overline
                    color: Theme.color.primary
                }

                Keys.onReturnPressed: page.open(medications.medicationIdAt(currentIndex))
                Keys.onEnterPressed: page.open(medications.medicationIdAt(currentIndex))
                Keys.onUpPressed: (event) => {
                    if (currentIndex <= 0)
                        searchField.forceActiveFocus()
                    else
                        event.accepted = false
                }

                delegate: ItemDelegate {
                    id: row

                    required property int index
                    required property string medicationId
                    required property string name

                    readonly property bool current: list.activeFocus && list.currentIndex === index

                    width: ListView.view.width
                    implicitHeight: 52
                    leftPadding: Theme.spacing.xl
                    rightPadding: Theme.spacing.lg
                    focusPolicy: Qt.NoFocus
                    hoverEnabled: true
                    onClicked: page.open(medicationId)

                    contentItem: RowLayout {
                        spacing: Theme.spacing.md

                        Icon {
                            name: "medication"
                            color: row.hovered || row.current ? Theme.color.primary : Theme.color.inkMuted
                        }
                        Text {
                            Layout.fillWidth: true
                            text: row.name
                            font: Theme.font.label
                            color: Theme.color.ink
                            elide: Text.ElideRight
                        }
                        Icon {
                            name: "chevron"
                            color: row.hovered || row.current ? Theme.color.primary : Theme.color.inkDisabled
                        }
                    }

                    background: Rectangle {
                        color: row.hovered || row.current ? Theme.color.surfaceHover : "transparent"

                        // Separator between rows of the same letter.
                        Rectangle {
                            visible: row.ListView.nextSection === row.ListView.section
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.leftMargin: Theme.spacing.xl
                            anchors.bottom: parent.bottom
                            height: Theme.size.border
                            color: Theme.color.divider
                        }

                        // Keyboard position in the list.
                        Rectangle {
                            anchors.fill: parent
                            anchors.leftMargin: Theme.spacing.sm
                            anchors.rightMargin: Theme.spacing.sm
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
            visible: medications.count === 0

            EmptyState {
                anchors.top: parent.top
                anchors.topMargin: Theme.spacing.xxl
                width: parent.width
                icon: page.searchText.length > 0 ? "search" : "medication"
                title: page.searchText.length > 0 ? qsTr("No medication found")
                                                  : qsTr("No medications yet")
                text: page.searchText.length > 0 ? qsTr("Check the spelling, or add it to the list.")
                                                 : qsTr("Add the medications you prescribe.")
                actionText: page.readOnly ? ""
                            : page.searchText.length > 0 ? qsTr("Add “%1”").arg(page.searchText)
                            : qsTr("New medication")
                onActionClicked: page.startNew()
            }
        }
    }
}

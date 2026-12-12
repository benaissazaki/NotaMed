pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Cabinet.Theme
import Cabinet.Components
import Cabinet.App

// The first page: the two things a visit starts with (a new patient, or finding one) and
// the recent consultations, by day. Shortcuts: Ctrl+N new patient, Ctrl+F find a patient;
// Up, Down and Enter in the list.
Page {
    id: page

    signal newPatientRequested()
    signal searchRequested()
    signal patientRequested(string id)

    background: Rectangle {
        color: Theme.color.background
    }

    Component.onCompleted: list.forceActiveFocus()

    PracticeController {
        id: practice
    }

    RecentConsultationsModel {
        id: consultations
    }

    Shortcut {
        sequences: [StandardKey.New]
        enabled: newPatient.enabled
        onActivated: page.newPatientRequested()
    }
    Shortcut {
        sequences: [StandardKey.Find]
        onActivated: page.searchRequested()
    }

    ColumnLayout {
        width: Math.min(760, page.availableWidth - 2 * Theme.spacing.page)
        x: (page.availableWidth - width) / 2
        y: Theme.spacing.xxl
        height: page.availableHeight - y - Theme.spacing.xl
        spacing: Theme.spacing.xl

        ColumnLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing.xs

            Text {
                Layout.fillWidth: true
                text: practice.doctorName.length > 0 ? qsTr("Hello, %1").arg(practice.doctorName)
                                                     : qsTr("Hello")
                font: Theme.font.title
                color: Theme.color.ink
                elide: Text.ElideRight
            }
            Text {
                Layout.fillWidth: true
                text: new Date().toLocaleDateString(Qt.locale(), "dddd d MMMM yyyy")
                font: Theme.font.body
                color: Theme.color.inkMuted
            }
        }

        RowLayout {
            spacing: Theme.spacing.md

            Button {
                id: newPatient
                text: qsTr("New patient")
                highlighted: true
                enabled: !AppServices.license.readOnly
                onClicked: page.newPatientRequested()
                ToolTip.visible: hovered
                ToolTip.delay: 600
                ToolTip.text: qsTr("Shortcut: Ctrl+N")
            }
            Button {
                text: qsTr("Find a patient")
                onClicked: page.searchRequested()
                ToolTip.visible: hovered
                ToolTip.delay: 600
                ToolTip.text: qsTr("Shortcut: Ctrl+F")
            }
        }

        Text {
            Layout.fillWidth: true
            text: qsTr("Recent consultations")
            font: Theme.font.sectionTitle
            color: Theme.color.ink
        }

        // The list: a card of rows, under a heading per day.
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.radius.lg
            color: Theme.color.surface
            border.width: Theme.size.border
            border.color: Theme.color.border

            EmptyState {
                anchors.centerIn: parent
                width: Math.min(parent.width - 2 * Theme.spacing.xl, 380)
                visible: consultations.count === 0
                icon: "calendar"
                title: qsTr("No consultations yet")
                text: qsTr("The latest ones will show here.")
            }

            ListView {
                id: list
                anchors.fill: parent
                anchors.margins: Theme.size.border
                // Room for the card's rounded corners.
                topMargin: Theme.spacing.sm
                bottomMargin: Theme.spacing.sm
                clip: true
                model: consultations
                currentIndex: -1
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: ScrollBar {}

                function openCurrent() {
                    const id = consultations.patientIdAt(currentIndex)
                    if (id.length > 0)
                        page.patientRequested(id)
                }
                Keys.onReturnPressed: openCurrent()
                Keys.onEnterPressed: openCurrent()

                section.property: "day"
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

                delegate: ItemDelegate {
                    id: row
                    objectName: "recentConsultation"

                    required property int index
                    required property string patientId
                    required property string lastName
                    required property string firstName
                    required property string summary

                    readonly property bool current: list.activeFocus && list.currentIndex === index

                    width: ListView.view.width
                    implicitHeight: 56
                    leftPadding: Theme.spacing.lg
                    rightPadding: Theme.spacing.md
                    focusPolicy: Qt.NoFocus
                    hoverEnabled: true
                    onClicked: page.patientRequested(patientId)

                    contentItem: RowLayout {
                        spacing: Theme.spacing.lg

                        Text {
                            Layout.preferredWidth: 260
                            text: row.lastName.toLocaleUpperCase() + " " + row.firstName
                            font: Theme.font.label
                            color: Theme.color.ink
                            elide: Text.ElideRight
                        }
                        Text {
                            Layout.fillWidth: true
                            text: row.summary || qsTr("No diagnosis written")
                            font: Theme.font.body
                            color: Theme.color.inkMuted
                            elide: Text.ElideRight
                        }
                        Icon {
                            name: "chevron"
                            color: row.hovered || row.current ? Theme.color.primary
                                                              : Theme.color.inkDisabled
                        }
                    }

                    background: Rectangle {
                        color: row.hovered || row.current ? Theme.color.surfaceHover : "transparent"

                        // Separator between rows of the same day.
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
    }
}

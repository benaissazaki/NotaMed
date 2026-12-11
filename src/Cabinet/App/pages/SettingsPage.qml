import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import Cabinet.Theme
import Cabinet.Components
import Cabinet.App

// Preferences: the practice's details for prescriptions (saved as they are typed), where
// the data is kept, and the licence.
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

            Text {
                text: qsTr("Prescriptions")
                font: Theme.font.sectionTitle
                color: Theme.color.ink
            }

            PracticeController {
                id: practice
            }

            FileDialog {
                id: logoFile
                title: qsTr("Choose the logo")
                fileMode: FileDialog.OpenFile
                nameFilters: [qsTr("Images (*.png *.jpg *.jpeg)")]
                currentFolder: StandardPaths.writableLocation(StandardPaths.PicturesLocation)
                onAccepted: practice.chooseLogo(selectedFile)
            }

            Card {
                Layout.fillWidth: true

                ColumnLayout {
                    width: parent.width
                    spacing: Theme.spacing.lg
                    enabled: !AppServices.license.readOnly

                    Text {
                        Layout.fillWidth: true
                        text: qsTr("Printed at the top of each prescription.")
                        font: Theme.font.body
                        color: Theme.color.inkMuted
                        wrapMode: Text.Wrap
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        columns: 2
                        columnSpacing: Theme.spacing.lg
                        rowSpacing: Theme.spacing.lg

                        FormField {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            Layout.alignment: Qt.AlignTop
                            label: qsTr("Doctor’s name")

                            TextInputField {
                                placeholderText: qsTr("e.g. Dr Karim Haddad")
                                text: practice.doctorName
                                onTextEdited: practice.doctorName = text
                            }
                        }

                        FormField {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            Layout.alignment: Qt.AlignTop
                            label: qsTr("Specialty")
                            optional: true

                            TextInputField {
                                placeholderText: qsTr("e.g. General medicine")
                                text: practice.specialty
                                onTextEdited: practice.specialty = text
                            }
                        }

                        FormField {
                            Layout.fillWidth: true
                            Layout.columnSpan: 2
                            label: qsTr("Address")
                            optional: true

                            TextAreaField {
                                value: practice.address
                                onEdited: (text) => practice.address = text
                            }
                        }

                        FormField {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            Layout.alignment: Qt.AlignTop
                            label: qsTr("Phone")
                            optional: true

                            TextInputField {
                                text: practice.phone
                                inputMethodHints: Qt.ImhDialableCharactersOnly
                                onTextEdited: practice.phone = text
                            }
                        }

                        FormField {
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            Layout.alignment: Qt.AlignTop
                            label: qsTr("Logo")
                            optional: true
                            helper: practice.logoError.length > 0 ? ""
                                    : qsTr("Printed at the top right.")
                            error: practice.logoError

                            RowLayout {
                                spacing: Theme.spacing.md

                                Rectangle {
                                    visible: practice.logo.toString().length > 0
                                    implicitWidth: 64
                                    implicitHeight: Theme.size.control
                                    radius: Theme.radius.sm
                                    color: "white"
                                    border.width: Theme.size.border
                                    border.color: Theme.color.border

                                    Image {
                                        anchors.fill: parent
                                        anchors.margins: Theme.spacing.xs
                                        source: practice.logo
                                        fillMode: Image.PreserveAspectFit
                                        sourceSize.height: 2 * Theme.size.control
                                        asynchronous: true
                                    }
                                }
                                Button {
                                    text: practice.logo.toString().length > 0
                                          ? qsTr("Change…") : qsTr("Choose an image…")
                                    onClicked: logoFile.open()
                                }
                                LinkButton {
                                    visible: practice.logo.toString().length > 0
                                    text: qsTr("Remove")
                                    onClicked: practice.removeLogo()
                                }
                            }
                        }
                    }

                    CheckBox {
                        text: qsTr("My paper already has the letterhead printed on it")
                        checked: practice.preprintedPaper
                        onToggled: practice.preprintedPaper = checked
                    }

                    FormField {
                        Layout.fillWidth: true
                        visible: practice.preprintedPaper
                        label: qsTr("Space to leave at the top")
                        helper: headerSpace.acceptableInput
                                ? qsTr("In millimetres, measured on the paper: the prescription starts below.")
                                : ""
                        error: headerSpace.acceptableInput ? ""
                               : qsTr("Between 0 and %1 mm.").arg(practice.maxHeaderSpaceMm)

                        TextInputField {
                            id: headerSpace
                            Layout.preferredWidth: 120
                            text: practice.headerSpaceMm
                            error: !acceptableInput
                            validator: IntValidator { bottom: 0; top: practice.maxHeaderSpaceMm }
                            onTextEdited: {
                                if (acceptableInput)
                                    practice.headerSpaceMm = parseInt(text)
                            }
                            // Left out of range: back to the value saved. (editingFinished
                            // never comes while the text is out of range.)
                            onActiveFocusChanged: {
                                if (!activeFocus && !acceptableInput)
                                    text = Qt.binding(() => practice.headerSpaceMm)
                            }
                        }
                    }

                    Text {
                        Layout.fillWidth: true
                        text: practice.error.length > 0 ? practice.error
                              : qsTr("Saved automatically.")
                        font: Theme.font.caption
                        color: practice.error.length > 0 ? Theme.color.danger : Theme.color.inkMuted
                        wrapMode: Text.Wrap
                    }
                }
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

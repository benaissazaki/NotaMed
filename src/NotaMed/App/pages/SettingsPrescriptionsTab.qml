import QtCore
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import NotaMed.Theme
import NotaMed.Components
import NotaMed.App

// Settings › Prescriptions: the practice's details printed on them, saved as they are typed.
ColumnLayout {
    id: root

    spacing: Theme.spacing.xl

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
                    label: qsTr("Order number")
                    optional: true

                    TextInputField {
                        objectName: "orderNumber"
                        text: practice.orderNumber
                        onTextEdited: practice.orderNumber = text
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
                    Layout.columnSpan: 2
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

            FormField {
                Layout.fillWidth: true
                label: qsTr("Text color")
                helper: qsTr("For everything printed except the logo.")
                stretchContent: false

                PrintColorField {
                    objectName: "textColor"
                    value: practice.textColor
                    onEdited: (value) => practice.textColor = value
                }
            }

            CheckBox {
                objectName: "printDate"
                text: qsTr("Print the date")
                checked: practice.printDate
                onToggled: practice.printDate = checked
            }

            CheckBox {
                objectName: "printTitle"
                text: qsTr("Print the title “Prescription”")
                checked: practice.printTitle
                onToggled: practice.printTitle = checked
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
                stretchContent: false

                NumberField {
                    id: headerSpace
                    value: practice.headerSpaceMm
                    to: practice.maxHeaderSpaceMm
                    onEdited: (number) => practice.headerSpaceMm = number
                }
            }

            FormField {
                Layout.fillWidth: true
                visible: practice.preprintedPaper
                label: qsTr("Space to leave at the bottom")
                helper: footerSpace.acceptableInput
                        ? qsTr("In millimetres, for the footer already printed on the paper; 0 for none.")
                        : ""
                error: footerSpace.acceptableInput ? ""
                       : qsTr("Between 0 and %1 mm.").arg(practice.maxFooterSpaceMm)
                stretchContent: false

                NumberField {
                    id: footerSpace
                    value: practice.footerSpaceMm
                    to: practice.maxFooterSpaceMm
                    onEdited: (number) => practice.footerSpaceMm = number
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

    OfficialMedicationsCard {
        Layout.fillWidth: true
    }
}

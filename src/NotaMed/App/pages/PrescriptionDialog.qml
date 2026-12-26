pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NotaMed.Theme
import NotaMed.Components
import NotaMed.App

// Shows a consultation's prescription as it will print, with the printer and paper to use.
// Enter prints (or cancels, on the Cancel button), Esc cancels. When it takes several pages,
// stays open after each one, to have the sheet turned over.
ModalPopup {
    id: dialog

    // Enter: what the focused button says, else print.
    function accept() {
        if (cancelButton.activeFocus)
            dialog.close()
        else
            printButton.clicked()
    }

    function openFor(consultationId) {
        printer.consultationId = consultationId
        open()
    }

    // Some pages are printed, and others are left.
    readonly property bool turning: printer.nextPage > 1
    readonly property bool nextIsBack: printer.nextPage % 2 === 0

    // After a page, a moment without printing: a second Enter or a double click must not
    // print the next one before the sheet is turned over.
    Timer {
        id: pause
        interval: 1500
    }

    maximumWidth: 520
    // A whole page fits in the window, beside the title, printer and buttons.
    readonly property real pageHeight: Math.min(480, (parent ? parent.height : 800) - 330)
    onOpened: printButton.forceActiveFocus()
    // The preview images hold the patient's details: dropped once closed.
    onClosed: printer.consultationId = ""

    PrescriptionPrinter {
        id: printer
    }

    contentItem: ColumnLayout {
        spacing: Theme.spacing.lg
        Keys.onReturnPressed: dialog.accept()
        Keys.onEnterPressed: dialog.accept()

        Text {
            Layout.fillWidth: true
            text: qsTr("Print the prescription")
            font: Theme.font.sectionTitle
            color: Theme.color.ink
            wrapMode: Text.Wrap
        }

        Text {
            Layout.fillWidth: true
            visible: printer.letterheadMissing
            text: qsTr("The practice’s details are not filled in yet: add them in Settings to print them at the top.")
            font: Theme.font.caption
            color: Theme.color.inkMuted
            wrapMode: Text.Wrap
        }

        // The pages, as they will print
        ScrollView {
            id: preview
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 160
            Layout.preferredHeight: pages.implicitHeight
            contentWidth: availableWidth
            clip: true

            Column {
                id: pages
                width: preview.availableWidth
                spacing: Theme.spacing.md

                Repeater {
                    model: printer.pages

                    delegate: Rectangle {
                        required property url modelData

                        // A5 proportions, as large as fits.
                        width: Math.min(pages.width, dialog.pageHeight * 148 / 210)
                        height: width * 210 / 148
                        anchors.horizontalCenter: parent.horizontalCenter
                        color: "white"
                        border.width: Theme.size.border
                        border.color: Theme.color.borderStrong

                        Image {
                            anchors.fill: parent
                            anchors.margins: Theme.size.border
                            source: parent.modelData
                            fillMode: Image.PreserveAspectFit
                            smooth: true
                            mipmap: true
                            asynchronous: true
                        }
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            visible: dialog.turning
            spacing: Theme.spacing.xs

            Text {
                objectName: "turnSheet"
                Layout.fillWidth: true
                text: dialog.nextIsBack
                      ? qsTr("Page %1 is printing. Once it is out, turn the sheet over, put it back in the printer, then print the back.").arg(printer.nextPage - 1)
                      : qsTr("Page %1 is printing. Once it is out, put a new sheet in the printer, then print page %2.").arg(printer.nextPage - 1).arg(printer.nextPage)
                font: Theme.font.heading
                color: Theme.color.ink
                wrapMode: Text.Wrap
            }
            LinkButton {
                text: qsTr("Print page %1 again").arg(printer.nextPage - 1)
                onClicked: {
                    printer.goBack()
                    printButton.forceActiveFocus()
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: !dialog.turning
            spacing: Theme.spacing.lg

            FormField {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignTop
                visible: printer.printers.length > 0
                label: qsTr("Printer")

                ComboBox {
                    model: printer.printers
                    currentIndex: printer.printers.indexOf(printer.printerName)
                    onActivated: printer.printerName = currentText
                }
            }

            FormField {
                // As wide as its choices, beside the printer.
                Layout.fillWidth: false
                Layout.preferredWidth: paperChoice.implicitWidth
                Layout.alignment: Qt.AlignTop
                label: qsTr("Paper")

                SegmentedControl {
                    id: paperChoice
                    value: printer.paper
                    model: [
                        { text: qsTr("A5 (half page)"), value: "A5", font: Theme.font.label },
                        { text: qsTr("A4"), value: "A4", font: Theme.font.label }
                    ]
                    onActivated: (value) => printer.paper = value
                }
            }
        }

        Text {
            Layout.fillWidth: true
            visible: text.length > 0
            text: printer.error.length > 0 ? printer.error
                  : printer.printers.length === 0 ? qsTr("No printer is installed on this computer.")
                  : printer.pages.length === 0 ? qsTr("This prescription cannot be read.")
                  : ""
            font: Theme.font.body
            color: Theme.color.danger
            wrapMode: Text.Wrap
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing.md

            Item { Layout.fillWidth: true }
            Button {
                id: cancelButton
                text: dialog.turning ? qsTr("Close") : qsTr("Cancel")
                flat: true
                onClicked: dialog.close()
                ToolTip.visible: hovered
                ToolTip.delay: 600
                ToolTip.text: qsTr("Shortcut: Esc")
            }
            Button {
                id: printButton
                text: !dialog.turning ? qsTr("Print")
                      : dialog.nextIsBack ? qsTr("Print the back")
                      : qsTr("Print page %1").arg(printer.nextPage)
                highlighted: true
                enabled: printer.pages.length > 0 && printer.printers.length > 0
                onClicked: {
                    if (!enabled || pause.running || !printer.print())
                        return
                    if (printer.nextPage > printer.pages.length)
                        dialog.close()
                    else
                        pause.start()
                }
                ToolTip.visible: hovered
                ToolTip.delay: 600
                ToolTip.text: qsTr("Shortcut: Enter")
            }
        }
    }
}

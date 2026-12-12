pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NotaMed.Theme
import NotaMed.Components

// Shown instead of Main when the data cannot be opened: says so, and what to do. There is
// no database here, so no AppServices.
ApplicationWindow {
    id: window

    // The data comes from a newer version of NotaMed.
    required property bool tooNew
    // What went wrong, for support.
    required property string details

    width: 620
    height: 460
    minimumWidth: 620
    minimumHeight: 460
    visible: true
    title: Theme.brand.name
    color: Theme.color.background
    font: Theme.font.body
    locale: LanguageManager.locale

    palette.button: Theme.color.surface
    palette.buttonText: Theme.color.ink
    palette.highlight: Theme.color.primary
    palette.highlightedText: Theme.color.primaryInk

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacing.xxl
        spacing: Theme.spacing.lg

        Text {
            Layout.fillWidth: true
            text: qsTr("NotaMed cannot open")
            font: Theme.font.title
            color: Theme.color.ink
            wrapMode: Text.Wrap
        }

        Text {
            Layout.fillWidth: true
            text: window.tooNew
                  ? qsTr("Your data was last used with a newer version of NotaMed. Install the latest version, then open NotaMed again.")
                  : qsTr("Your data could not be read. Restart the computer, then open NotaMed again.")
            font: Theme.font.body
            color: Theme.color.ink
            wrapMode: Text.Wrap
        }

        Text {
            Layout.fillWidth: true
            text: qsTr("NotaMed has deleted nothing. If this message comes back, contact the person who gave you NotaMed, with a report.")
            font: Theme.font.body
            color: Theme.color.ink
            wrapMode: Text.Wrap
        }

        Text {
            Layout.fillWidth: true
            text: window.details
            font: Theme.font.labelSmall
            color: Theme.color.inkMuted
            wrapMode: Text.Wrap
        }

        SupportReportPanel {
            Layout.fillWidth: true
        }

        Item { Layout.fillHeight: true }

        Button {
            Layout.alignment: Qt.AlignRight
            text: qsTr("Close")
            highlighted: true
            focus: true
            onClicked: window.close()
        }
    }
}

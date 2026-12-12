import QtQuick
import QtQuick.Layouts
import NotaMed.Theme
import NotaMed.Components
import NotaMed.App

// Settings › Support: the version, and the report to send when something is wrong.
Card {
    ColumnLayout {
        width: parent.width
        spacing: Theme.spacing.lg

        Text {
            text: Theme.brand.name + " " + Qt.application.version
            font: Theme.font.label
            color: Theme.color.ink
        }

        Text {
            Layout.fillWidth: true
            text: qsTr("If something is wrong, create a report and send it to the person who gave you NotaMed. It describes this computer and the latest errors. It holds nothing about your patients.")
            font: Theme.font.body
            color: Theme.color.inkMuted
            wrapMode: Text.Wrap
        }

        SupportReportPanel {
            Layout.fillWidth: true
        }

        Text {
            Layout.fillWidth: true
            text: qsTr("NotaMed uses Qt, under the GNU LGPL licence, and other free software. The legal notices are in the “licenses” folder, where NotaMed is installed.")
            font: Theme.font.caption
            color: Theme.color.inkMuted
            wrapMode: Text.Wrap
        }
    }
}

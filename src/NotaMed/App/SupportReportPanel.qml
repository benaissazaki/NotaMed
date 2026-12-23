import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NotaMed.Theme
import NotaMed.Components

// « Créer un rapport », and then where it is, with a link to read it.
ColumnLayout {
    id: root

    spacing: Theme.spacing.md

    SupportReport {
        id: report
        objectName: "supportReport"
    }

    Button {
        text: qsTr("Create a report")
        onClicked: report.create()
    }

    Text {
        Layout.fillWidth: true
        visible: text.length > 0
        text: report.error.length > 0 ? report.error
              : report.fileName.length > 0 ? qsTr("The report is on the desktop: « %1 ».").arg(report.fileName)
              : ""
        font: Theme.font.body
        color: report.error.length > 0 ? Theme.color.danger : Theme.color.ink
        wrapMode: Text.Wrap
    }

    LinkButton {
        visible: report.fileName.length > 0
        text: qsTr("Read the report")
        onClicked: Qt.openUrlExternally(report.file)
    }

    Text {
        objectName: "supportContact"
        Layout.fillWidth: true
        text: qsTr("Support: %1 · %2").arg(Theme.brand.supportPhone).arg(Theme.brand.supportEmail)
        font: Theme.font.heading
        color: Theme.color.ink
        wrapMode: Text.Wrap
    }
}

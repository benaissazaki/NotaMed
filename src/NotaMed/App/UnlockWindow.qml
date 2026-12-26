pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NotaMed.Theme
import NotaMed.Components

// Shown before Main when the data is encrypted: asks for the password, or for the recovery code
// and then a new password. There is no database yet, so no AppServices.
ApplicationWindow {
    id: window

    required property Unlocker unlocker

    // "password", "code" or "newPassword".
    property string step: "password"

    function showStep(next) {
        unlocker.clearError()
        step = next
        Qt.callLater(focusFirst)
    }

    function focusFirst() {
        const field = step === "password" ? password : step === "code" ? code : newPassword
        field.forceActiveFocus()
        field.selectAll()
    }

    function submit() {
        if (step === "password")
            unlocker.unlock(password.text)
        else if (step === "newPassword")
            unlocker.choosePassword(newPassword.text, repeated.text)
        else if (unlocker.checkCode(code.text))
            showStep("newPassword")
        if (unlocker.error.length > 0)
            focusFirst()
    }

    width: 620
    height: 480
    minimumWidth: 620
    minimumHeight: 480
    visible: true
    title: Theme.brand.name
    color: Theme.color.background
    font: Theme.font.body
    locale: LanguageManager.locale

    palette.button: Theme.color.surface
    palette.buttonText: Theme.color.ink
    palette.highlight: Theme.color.primary
    palette.highlightedText: Theme.color.primaryInk

    Component.onCompleted: focusFirst()

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.spacing.xxl
        spacing: Theme.spacing.lg

        Text {
            Layout.fillWidth: true
            text: window.step === "password" ? qsTr("Your data is protected")
                : window.step === "code" ? qsTr("Password forgotten")
                : qsTr("Choose a new password")
            font: Theme.font.title
            color: Theme.color.ink
            wrapMode: Text.Wrap
        }

        Text {
            Layout.fillWidth: true
            text: window.step === "password" ? qsTr("Type your password to open NotaMed.")
                : window.step === "code" ? qsTr("Type the recovery code: it is on the sheet printed or written down when the password was chosen. Dashes and capitals do not matter.")
                : qsTr("The code is right. The recovery code stays the same: keep your sheet.")
            font: Theme.font.body
            color: Theme.color.ink
            wrapMode: Text.Wrap
        }

        FormField {
            Layout.fillWidth: true
            visible: window.step === "password"
            label: qsTr("Password")
            error: window.unlocker.error

            PasswordField {
                id: password
                objectName: "password"
                error: window.unlocker.error.length > 0
                onTextEdited: window.unlocker.clearError()
                onAccepted: window.submit()
            }
        }

        FormField {
            Layout.fillWidth: true
            visible: window.step === "code"
            label: qsTr("Recovery code")
            error: window.unlocker.error

            TextInputField {
                id: code
                objectName: "code"
                inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText
                placeholderText: "XXXX-XXXX-XXXX-XXXX-XXXX-XXXX"
                error: window.unlocker.error.length > 0
                onTextEdited: window.unlocker.clearError()
                onAccepted: window.submit()
            }
        }

        FormField {
            Layout.fillWidth: true
            visible: window.step === "newPassword"
            label: qsTr("New password")

            PasswordField {
                id: newPassword
                objectName: "newPassword"
                onTextEdited: window.unlocker.clearError()
                onAccepted: window.submit()
            }
        }

        FormField {
            Layout.fillWidth: true
            visible: window.step === "newPassword"
            label: qsTr("The same password again")
            error: window.unlocker.error

            PasswordField {
                id: repeated
                objectName: "repeated"
                error: window.unlocker.error.length > 0
                onTextEdited: window.unlocker.clearError()
                onAccepted: window.submit()
            }
        }

        LinkButton {
            visible: window.step !== "newPassword"
            text: window.step === "password" ? qsTr("I forgot my password")
                                             : qsTr("Back to the password")
            Keys.onReturnPressed: clicked()
            Keys.onEnterPressed: clicked()
            onClicked: window.showStep(window.step === "password" ? "code" : "password")
        }

        Item { Layout.fillHeight: true }

        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing.md

            Text {
                Layout.fillWidth: true
                text: qsTr("Support: %1 · %2").arg(Theme.brand.supportPhone).arg(Theme.brand.supportEmail)
                font: Theme.font.caption
                color: Theme.color.inkMuted
                wrapMode: Text.Wrap
            }
            Button {
                text: window.step === "code" ? qsTr("Continue") : qsTr("Open NotaMed")
                highlighted: true
                Keys.onReturnPressed: clicked()
                Keys.onEnterPressed: clicked()
                onClicked: window.submit()
            }
        }
    }
}

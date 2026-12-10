pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import Cabinet.Theme

ApplicationWindow {
    id: window

    width: 1180
    height: 760
    minimumWidth: 880
    minimumHeight: 620
    visible: true
    title: Theme.brand.name

    color: Theme.color.background
    font: Theme.font.body
    // Controls (and their popups) mirror for right-to-left locales.
    locale: LanguageManager.locale

    // Closing with unsaved edits asks first, like leaving the section does.
    property bool closeConfirmed: false
    onClosing: (close) => {
        const shell = stack.currentItem as AppShell
        if (closeConfirmed || !shell || !shell.hasUnsavedChanges)
            return
        close.accepted = false
        shell.guarded(() => {
            window.closeConfirmed = true
            Qt.callLater(window.close)
        })
    }

    palette.window: Theme.color.background
    palette.windowText: Theme.color.ink
    palette.base: Theme.color.surface
    palette.text: Theme.color.ink
    palette.button: Theme.color.surface
    palette.buttonText: Theme.color.ink
    palette.highlight: Theme.color.primary
    palette.highlightedText: Theme.color.primaryInk
    palette.placeholderText: Theme.color.placeholder
    palette.mid: Theme.color.borderStrong

    // Plain items (rows, anchors) mirror too.
    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: LanguageManager.rightToLeft
        LayoutMirroring.childrenInherit: true

        StackView {
            id: stack
            anchors.fill: parent
            initialItem: AppServices.onboarded ? shellPage : welcomePage

            pushEnter: Transition {
                NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.motion.slow; easing.type: Theme.motion.easing }
                NumberAnimation { property: "y"; from: 24; to: 0; duration: Theme.motion.slow; easing.type: Theme.motion.easing }
            }
            pushExit: Transition {
                NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.motion.normal }
            }
            replaceEnter: pushEnter
            replaceExit: pushExit
        }
    }

    Component {
        id: welcomePage
        WelcomePage {
            onStarted: stack.push(onboardingPage)
        }
    }

    Component {
        id: onboardingPage
        OnboardingPage {
            onBackToWelcome: stack.pop()
            onFinished: {
                AppServices.completeOnboarding()
                stack.replace(null, shellPage)
            }
        }
    }

    Component {
        id: shellPage
        AppShell {}
    }
}

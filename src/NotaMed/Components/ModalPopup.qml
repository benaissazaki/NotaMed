import QtQuick
import QtQuick.Controls
import NotaMed.Theme

// Modal surface centered in the window, over a scrim; closes with Escape. Its content
// is laid out right to left in Arabic (popups live outside the mirrored page).
Popup {
    id: popup

    // Widest it gets; narrower windows keep a margin around it.
    property int maximumWidth: 420

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(maximumWidth, parent ? parent.width - 2 * Theme.spacing.xl : maximumWidth)
    height: Math.min(implicitHeight, parent ? parent.height - 2 * Theme.spacing.xl : implicitHeight)
    padding: Theme.spacing.xl
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape

    Overlay.modal: Rectangle {
        color: Theme.color.scrim
    }

    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.motion.fast }
        NumberAnimation { property: "scale"; from: 0.96; to: 1; duration: Theme.motion.normal; easing.type: Theme.motion.easing }
    }

    background: Rectangle {
        radius: Theme.radius.xl
        color: Theme.color.surface
        border.width: Theme.size.border
        border.color: Theme.color.border
    }
}

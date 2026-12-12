import QtQuick

// Covers what just appeared under the pointer for the time of a double-click, so that the
// second click of one does not press something the user has not seen yet. Place it above
// the content and call start() when that content changes.
MouseArea {
    id: root

    function start() {
        timer.restart()
    }

    visible: timer.running
    acceptedButtons: Qt.AllButtons

    Timer {
        id: timer
        interval: Application.styleHints.mouseDoubleClickInterval
    }
}

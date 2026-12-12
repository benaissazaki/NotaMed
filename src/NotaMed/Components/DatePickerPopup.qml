pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NotaMed.Theme

// Casbah calendar popup: month view with a year view for long jumps.
// Keyboard: arrows move the focused day (mirrored in right-to-left), Page Up/Down
// change month, Enter or Space picks, Escape closes.
Popup {
    id: popup

    signal picked(date date)

    // Day shown as selected; null when the field is empty or invalid.
    property var selectedDate: null
    property int month: 0
    property int year: 2000
    property date focusDate: new Date()
    property bool yearMode: false

    readonly property int firstYearShown: Math.floor(year / 12) * 12

    function openAt(date, selected) {
        selectedDate = selected
        focusDate = date
        month = date.getMonth()
        year = date.getFullYear()
        yearMode = false
        open()
    }

    function sameDay(a, b) {
        return a && b && a.getFullYear() === b.getFullYear() && a.getMonth() === b.getMonth()
               && a.getDate() === b.getDate()
    }

    function showMonth(delta) {
        const d = new Date(year, month + delta, 1)
        month = d.getMonth()
        year = d.getFullYear()
    }

    function moveFocus(days, months) {
        const d = new Date(focusDate.getFullYear(), focusDate.getMonth() + months,
                           focusDate.getDate() + days)
        focusDate = d
        month = d.getMonth()
        year = d.getFullYear()
    }

    width: 328
    padding: Theme.spacing.lg
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent

    onOpened: content.forceActiveFocus()

    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.motion.fast }
        NumberAnimation { property: "scale"; from: 0.97; to: 1; duration: Theme.motion.normal; easing.type: Theme.motion.easing }
    }
    exit: Transition {
        NumberAnimation { property: "opacity"; to: 0; duration: Theme.motion.fast }
    }

    background: Rectangle {
        radius: Theme.radius.lg
        color: Theme.color.surface
        border.width: Theme.size.border
        border.color: Theme.color.border

        // Floating layer: the one place for a shadow.
        Rectangle {
            z: -1
            anchors.fill: parent
            anchors.topMargin: 6
            anchors.bottomMargin: -4
            anchors.leftMargin: 2
            anchors.rightMargin: 2
            radius: parent.radius
            color: Theme.color.shadow
            opacity: 0.45
        }
    }

    contentItem: ColumnLayout {
        id: content

        spacing: Theme.spacing.md
        focus: true
        // Popups live in the window overlay, outside the mirrored page: mirror here too.
        LayoutMirroring.enabled: Theme.rightToLeft
        LayoutMirroring.childrenInherit: true

        Keys.onPressed: (event) => {
            if (popup.yearMode)
                return
            const forward = Theme.rightToLeft ? -1 : 1
            switch (event.key) {
            case Qt.Key_Left: popup.moveFocus(-forward, 0); break
            case Qt.Key_Right: popup.moveFocus(forward, 0); break
            case Qt.Key_Up: popup.moveFocus(-7, 0); break
            case Qt.Key_Down: popup.moveFocus(7, 0); break
            case Qt.Key_PageUp: popup.moveFocus(0, -1); break
            case Qt.Key_PageDown: popup.moveFocus(0, 1); break
            case Qt.Key_Return:
            case Qt.Key_Enter:
            case Qt.Key_Space: popup.picked(popup.focusDate); break
            default: return
            }
            event.accepted = true
        }

        // Header: previous, month and year (opens the year view), next.
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.spacing.xs

            RoundIconButton {
                iconName: "chevron"
                iconRotation: 180
                Accessible.name: popup.yearMode ? qsTr("Previous years") : qsTr("Previous month")
                onClicked: popup.yearMode ? popup.year -= 12 : popup.showMonth(-1)
            }

            AbstractButton {
                id: titleButton
                Layout.fillWidth: true
                implicitHeight: 36
                hoverEnabled: true
                Accessible.name: qsTr("Choose a year")
                onClicked: popup.yearMode = !popup.yearMode

                contentItem: Text {
                    text: popup.yearMode
                          ? popup.firstYearShown + " – " + (popup.firstYearShown + 11)
                          : Qt.locale().standaloneMonthName(popup.month, Locale.LongFormat) + " " + popup.year
                    font: Theme.font.sectionTitle
                    color: titleButton.hovered ? Theme.color.primary : Theme.color.ink
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }
                background: null
            }

            RoundIconButton {
                iconName: "chevron"
                Accessible.name: popup.yearMode ? qsTr("Next years") : qsTr("Next month")
                onClicked: popup.yearMode ? popup.year += 12 : popup.showMonth(1)
            }
        }

        // Month view
        ColumnLayout {
            Layout.fillWidth: true
            visible: !popup.yearMode
            spacing: Theme.spacing.xs

            DayOfWeekRow {
                Layout.fillWidth: true
                locale: Qt.locale()
                delegate: Text {
                    required property var model
                    text: model.shortName
                    font: Theme.font.caption
                    color: Theme.color.inkMuted
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            MonthGrid {
                id: grid
                Layout.fillWidth: true
                month: popup.month
                year: popup.year
                locale: Qt.locale()
                spacing: 2

                onClicked: (date) => popup.picked(date)

                delegate: Item {
                    id: day

                    required property var model

                    readonly property bool inMonth: model.month === popup.month
                    readonly property bool selected: popup.sameDay(model.date, popup.selectedDate)
                    readonly property bool focused: content.activeFocus && popup.sameDay(model.date, popup.focusDate)

                    implicitWidth: 38
                    implicitHeight: 38

                    Rectangle {
                        anchors.centerIn: parent
                        width: 36
                        height: 36
                        radius: Theme.radius.pill
                        color: day.selected ? Theme.color.primary
                             : hover.hovered && day.inMonth ? Theme.color.surfaceHover
                             : "transparent"
                        border.width: day.focused ? Theme.size.focusBorder
                                    : day.model.today ? 1.5 : 0
                        border.color: day.focused ? Theme.color.primary : Theme.color.brass

                        Text {
                            anchors.centerIn: parent
                            text: day.model.day
                            font: Theme.font.body
                            color: day.selected ? Theme.color.primaryInk
                                 : day.inMonth ? Theme.color.ink
                                 : Theme.color.inkDisabled
                        }
                    }

                    HoverHandler {
                        id: hover
                        cursorShape: Qt.PointingHandCursor
                    }
                }
            }
        }

        // Year view: twelve years at a time.
        GridLayout {
            Layout.fillWidth: true
            visible: popup.yearMode
            columns: 3
            rowSpacing: Theme.spacing.xs
            columnSpacing: Theme.spacing.xs

            Repeater {
                model: 12

                delegate: AbstractButton {
                    id: yearButton

                    required property int index
                    readonly property int value: popup.firstYearShown + index
                    readonly property bool current: value === popup.year

                    Layout.fillWidth: true
                    implicitHeight: 40
                    hoverEnabled: true
                    text: value
                    onClicked: {
                        popup.year = value
                        popup.yearMode = false
                    }

                    contentItem: Text {
                        text: yearButton.text
                        font: Theme.font.body
                        color: yearButton.current ? Theme.color.primaryInk : Theme.color.ink
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        radius: Theme.radius.pill
                        color: yearButton.current ? Theme.color.primary
                             : yearButton.hovered ? Theme.color.surfaceHover
                             : "transparent"
                    }
                }
            }
        }

        // Footer
        RowLayout {
            Layout.fillWidth: true

            LinkButton {
                text: qsTr("Today")
                onClicked: popup.picked(new Date())
            }
            Item { Layout.fillWidth: true }
            LinkButton {
                text: qsTr("Close")
                onClicked: popup.close()
            }
        }
    }

    component RoundIconButton: AbstractButton {
        id: iconButton

        property string iconName
        property real iconRotation: 0

        implicitWidth: 36
        implicitHeight: 36
        hoverEnabled: true

        contentItem: Item {
            Icon {
                anchors.centerIn: parent
                name: iconButton.iconName
                rotation: iconButton.iconRotation
                color: iconButton.hovered ? Theme.color.primary : Theme.color.inkMuted
            }
        }
        background: Rectangle {
            radius: Theme.radius.pill
            color: iconButton.hovered ? Theme.color.surfaceHover : "transparent"
        }
    }
}

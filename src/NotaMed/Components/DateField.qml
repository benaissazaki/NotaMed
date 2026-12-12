pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Templates as T
import NotaMed.Theme
import NotaMed.Style

// Date in three parts, DD / MM / YYYY, edited like an HTML date input: clicking a part
// selects it, typing replaces it and moves on to the next part once it is complete,
// arrows step through parts (left, right) or values (up, down), Backspace clears a part.
// A calendar opens from the button at the end of the field, or with Alt+Down.
//
// `text` is the date the field shows, set by the caller (usually a binding); the field
// never assigns it, so the binding keeps working. Every change, typed or picked, is
// emitted once with `edited`: "" when empty, "DD/MM/YYYY" when complete, and with
// "DD", "MM" or "YYYY" in place of the parts still missing.
T.Control {
    id: root

    property string text
    property bool error: false

    readonly property alias picker: popup
    readonly property int buttonSpace: Theme.size.controlCompact + Theme.spacing.xxs

    // The parts as typed, digits only, "" when missing.
    property string day
    property string month
    property string year
    // The part being edited: 0 day, 1 month, 2 year, -1 none.
    property int part: -1
    // Digits typed so far in the current part, so a second digit completes the first.
    property int typed: 0

    // What the field holds, in the format `edited` emits.
    readonly property string typedText: day.length === 0 && month.length === 0 && year.length === 0
        ? ""
        : (day.length ? pad(day) : "DD") + "/" + (month.length ? pad(month) : "MM") + "/"
          + (year.length ? year : "YYYY")

    signal edited(string text)

    onTextChanged: {
        if (text !== typedText)
            load(text)
    }
    Component.onCompleted: load(text)

    onActiveFocusChanged: {
        if (activeFocus) {
            if (part < 0)
                part = focusReason === Qt.BacktabFocusReason ? 2 : 0
        } else {
            part = -1
        }
        typed = 0
    }

    function pad(digits) {
        return digits.length < 2 ? "0" + digits : digits
    }

    // Shows `value` ("DD/MM/YYYY", possibly with parts missing); anything else clears.
    function load(value) {
        const match = /^\s*(\d{1,2}|DD)\/(\d{1,2}|MM)\/(\d{1,4}|YYYY)\s*$/.exec(value)
        day = match && match[1] !== "DD" ? match[1] : ""
        month = match && match[2] !== "MM" ? match[2] : ""
        year = match && match[3] !== "YYYY" ? match[3] : ""
        typed = 0
    }

    // Runs `change`, then emits `edited` if the field changed.
    function apply(change) {
        const before = typedText
        change()
        if (typedText !== before)
            edited(typedText)
    }

    // The typed date, or null when the field does not hold a valid date.
    function parsedDate() {
        if (day.length === 0 || month.length === 0 || year.length !== 4)
            return null
        const d = Number(day)
        const m = Number(month) - 1
        const date = new Date(Number(year), m, d)
        return date.getMonth() === m && date.getDate() === d ? date : null
    }

    function formatDate(date) {
        const pad = (n) => (n < 10 ? "0" : "") + n
        return pad(date.getDate()) + "/" + pad(date.getMonth() + 1) + "/" + date.getFullYear()
    }

    function openPicker() {
        const current = parsedDate()
        popup.openAt(current ?? new Date(), current)
    }

    function pick(date) {
        apply(() => {
            day = String(date.getDate())
            month = String(date.getMonth() + 1)
            year = String(date.getFullYear())
        })
        typed = 0
        popup.close()
        forceActiveFocus()
    }

    // Selects one part, as clicking it does.
    function selectPart(index) {
        part = index
        typed = 0
        if (!activeFocus)
            forceActiveFocus(Qt.MouseFocusReason)
    }

    function setPart(index, value) {
        if (index === 0)
            day = value
        else if (index === 1)
            month = value
        else
            year = value
    }

    function partValue(index) {
        return index === 0 ? day : index === 1 ? month : year
    }

    function typeDigit(digit) {
        if (part < 0)
            part = 0
        if (part === 2) {
            year = (typed > 0 ? year : "") + digit
            // A fifth digit starts the year over.
            typed = typed < 3 ? typed + 1 : 0
            return
        }
        const max = part === 0 ? 31 : 12
        if (typed > 0) {
            const value = Number(partValue(part)) * 10 + digit
            setPart(part, String(Math.min(Math.max(value, 1), max)))
            moveTo(part + 1)
        } else if (digit * 10 > max) {
            // No second digit could follow: 4 can only be the 4th.
            setPart(part, String(digit))
            moveTo(part + 1)
        } else {
            setPart(part, String(digit))
            typed = 1
        }
    }

    function step(delta) {
        if (part < 0)
            part = 0
        const current = partValue(part)
        if (part === 2) {
            const value = current.length ? Number(current) + delta : new Date().getFullYear()
            year = String(Math.min(Math.max(value, 1), 9999))
        } else {
            const max = part === 0 ? 31 : 12
            let value = current.length ? Number(current) + delta : (delta > 0 ? 1 : max)
            if (value > max)
                value = 1
            else if (value < 1)
                value = max
            setPart(part, String(value))
        }
        typed = 0
    }

    function moveTo(index) {
        part = Math.min(Math.max(index, 0), 2)
        typed = 0
    }

    // Reads a date pasted as DD/MM/YYYY (any separator) or YYYY-MM-DD.
    function paste() {
        clipboard.text = ""
        clipboard.paste()
        const value = clipboard.text.trim()
        const dayFirst = /^(\d{1,2})\D(\d{1,2})\D(\d{4})$/.exec(value)
        const yearFirst = /^(\d{4})-(\d{1,2})-(\d{1,2})$/.exec(value)
        if (!dayFirst && !yearFirst)
            return
        apply(() => {
            day = String(Number(dayFirst ? dayFirst[1] : yearFirst[3]))
            month = String(Number(dayFirst ? dayFirst[2] : yearFirst[2]))
            year = dayFirst ? dayFirst[3] : yearFirst[1]
        })
        typed = 0
    }

    function copy() {
        if (typedText.length === 0)
            return
        clipboard.text = typedText
        clipboard.selectAll()
        clipboard.copy()
    }

    // The digit a key types, Latin or Arabic-Indic, or -1.
    function digitOf(event) {
        if (event.key >= Qt.Key_0 && event.key <= Qt.Key_9)
            return event.key - Qt.Key_0
        const code = event.text.length === 1 ? event.text.charCodeAt(0) : 0
        if (code >= 0x0660 && code <= 0x0669)
            return code - 0x0660
        if (code >= 0x06F0 && code <= 0x06F9)
            return code - 0x06F0
        return -1
    }

    Keys.onPressed: (event) => {
        const control = event.modifiers & (Qt.ControlModifier | Qt.MetaModifier)
        if (event.modifiers & Qt.AltModifier) {
            if (event.key === Qt.Key_Down) {
                openPicker()
                event.accepted = true
            }
            return
        }
        if (control) {
            if (event.key === Qt.Key_V) {
                paste()
                event.accepted = true
            } else if (event.key === Qt.Key_C) {
                copy()
                event.accepted = true
            }
            return
        }

        const digit = digitOf(event)
        if (digit >= 0) {
            apply(() => typeDigit(digit))
            event.accepted = true
            return
        }

        switch (event.key) {
        case Qt.Key_Left:
            moveTo(part - 1)
            break
        case Qt.Key_Right:
            moveTo(part + 1)
            break
        case Qt.Key_Home:
            moveTo(0)
            break
        case Qt.Key_End:
            moveTo(2)
            break
        case Qt.Key_Up:
            apply(() => step(1))
            break
        case Qt.Key_Down:
            apply(() => step(-1))
            break
        case Qt.Key_Backspace:
            if (partValue(part).length)
                apply(() => setPart(part, ""))
            else
                moveTo(part - 1)
            typed = 0
            break
        case Qt.Key_Delete:
            apply(() => setPart(part, ""))
            typed = 0
            break
        case Qt.Key_Tab:
            // Through the parts first, then on to the next field.
            if (part >= 2)
                return
            moveTo(part + 1)
            break
        case Qt.Key_Backtab:
            if (part <= 0)
                return
            moveTo(part - 1)
            break
        default:
            // A separator finishes the part being typed.
            if (event.text.length === 1 && "/.-, ".includes(event.text)) {
                if (partValue(part).length)
                    moveTo(part + 1)
                break
            }
            return
        }
        event.accepted = true
    }

    focusPolicy: Qt.StrongFocus
    activeFocusOnTab: true
    hoverEnabled: true

    implicitWidth: Math.max(implicitBackgroundWidth,
                            parts.implicitWidth + leftPadding + rightPadding + buttonSpace)
    implicitHeight: implicitBackgroundHeight

    leftPadding: Theme.spacing.md
    rightPadding: Theme.spacing.md

    Accessible.role: Accessible.EditableText
    Accessible.name: qsTr("Date")
    Accessible.description: typedText

    background: FieldBackground {
        target: root
        hovered: root.hovered
        error: root.error
    }

    // The parts, laid out from the start of the field (mirrored with the layout), but
    // always read DD/MM/YYYY from left to right.
    Item {
        id: partsArea
        anchors.left: parent.left
        anchors.leftMargin: root.leftPadding
        anchors.right: openButton.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom

        TapHandler {
            // Selects the part nearest to the click.
            onTapped: (point) => {
                let nearest = 0
                let distance = Infinity
                for (let i = 0; i < 3; ++i) {
                    const item = partsRepeater.itemAt(i)
                    const center = item.mapToItem(partsArea, item.width / 2, 0).x
                    const d = Math.abs(center - point.position.x)
                    if (d < distance) {
                        distance = d
                        nearest = i
                    }
                }
                root.selectPart(nearest)
            }
        }

        Row {
            id: parts
            LayoutMirroring.enabled: false
            LayoutMirroring.childrenInherit: true
            x: root.LayoutMirroring.enabled ? partsArea.width - width : 0
            anchors.verticalCenter: parent.verticalCenter

            Repeater {
                id: partsRepeater
                model: [qsTr("DD"), qsTr("MM"), qsTr("YYYY")]

                Row {
                    id: partRow
                    required property int index
                    required property string modelData
                    readonly property string value: index === 0 ? root.day
                                                  : index === 1 ? root.month : root.year

                    Text {
                        visible: partRow.index > 0
                        anchors.verticalCenter: parent.verticalCenter
                        text: "/"
                        font: Theme.font.body
                        color: !root.enabled ? Theme.color.inkDisabled
                             : root.typedText.length ? Theme.color.ink : Theme.color.placeholder
                    }

                    Rectangle {
                        id: partBox
                        objectName: "datePart" + partRow.index
                        anchors.verticalCenter: parent.verticalCenter
                        implicitWidth: label.implicitWidth + 4
                        implicitHeight: label.implicitHeight
                        radius: Theme.radius.xs
                        color: root.activeFocus && root.part === partRow.index
                               ? Theme.color.primarySubtle : "transparent"

                        Text {
                            id: label
                            anchors.centerIn: parent
                            text: partRow.value.length === 0 ? partRow.modelData
                                : partRow.index < 2 ? root.pad(partRow.value) : partRow.value
                            font: Theme.font.body
                            color: !root.enabled ? Theme.color.inkDisabled
                                 : partRow.value.length ? Theme.color.ink : Theme.color.placeholder
                        }
                    }
                }
            }
        }
    }

    // Holds copied and pasted text: QML reaches the clipboard only through a text input.
    TextInput {
        id: clipboard
        visible: false
    }

    T.AbstractButton {
        id: openButton
        anchors.right: parent.right
        anchors.rightMargin: Theme.spacing.xs + 2
        anchors.verticalCenter: parent.verticalCenter
        implicitWidth: Theme.size.controlCompact
        implicitHeight: Theme.size.controlCompact
        hoverEnabled: true
        focusPolicy: Qt.NoFocus
        Accessible.name: qsTr("Choose a date")
        onClicked: popup.opened ? popup.close() : root.openPicker()

        contentItem: Item {
            Icon {
                anchors.centerIn: parent
                name: "calendar"
                color: openButton.hovered || popup.opened ? Theme.color.primary : Theme.color.inkMuted
            }
        }
        background: Rectangle {
            radius: Theme.radius.pill
            color: openButton.hovered || popup.opened ? Theme.color.primarySubtle : "transparent"
        }
    }

    DatePickerPopup {
        id: popup
        y: root.height + Theme.spacing.xs
        x: Theme.rightToLeft ? root.width - width : 0
        onPicked: (date) => root.pick(date)
    }
}

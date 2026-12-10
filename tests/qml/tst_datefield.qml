import QtQuick
import QtTest
import Cabinet.Components

Item {
    id: root

    width: 600
    height: 700

    property string boundText: "10/01/2026"

    Component {
        id: fieldComponent
        DateField {
            width: 300
            text: root.boundText
        }
    }

    Component {
        id: spyComponent
        SignalSpy {}
    }

    TestCase {
        name: "DateField"
        when: windowShown

        function createField() {
            const field = createTemporaryObject(fieldComponent, root)
            verify(field)
            return field
        }

        function openPicker(field) {
            field.openPicker()
            tryCompare(field.picker, "opened", true)
        }

        function cleanup() {
            testHelper.setRightToLeft(false)
            root.boundText = "10/01/2026"
        }

        function test_parsesTypedDate() {
            const field = createField()
            const date = field.parsedDate()
            compare(date.getFullYear(), 2026)
            compare(date.getMonth(), 0)
            compare(date.getDate(), 10)

            root.boundText = "31/02/2026"
            compare(field.parsedDate(), null)
            root.boundText = "1/2/2026"
            compare(field.parsedDate().getMonth(), 1)
            root.boundText = "2026-01-10"
            compare(field.parsedDate(), null)
        }

        function test_opensOnTypedMonth() {
            const field = createField()
            openPicker(field)
            compare(field.picker.month, 0)
            compare(field.picker.year, 2026)
            verify(field.picker.sameDay(field.picker.selectedDate, new Date(2026, 0, 10)))
        }

        function test_opensOnTodayWhenEmpty() {
            root.boundText = ""
            const field = createField()
            openPicker(field)
            const today = new Date()
            compare(field.picker.month, today.getMonth())
            compare(field.picker.year, today.getFullYear())
            compare(field.picker.selectedDate, null)
        }

        function test_keyboardPicksDay() {
            const field = createField()
            const spy = createTemporaryObject(spyComponent, root, { target: field, signalName: "edited" })
            openPicker(field)
            keyClick(Qt.Key_Right)
            keyClick(Qt.Key_Down)
            keyClick(Qt.Key_Return)
            compare(field.typedText, "18/01/2026")
            compare(spy.count, 1)
            compare(spy.signalArguments[0][0], "18/01/2026")
            tryCompare(field.picker, "visible", false)
        }

        function test_arrowsMirrorInRightToLeft() {
            testHelper.setRightToLeft(true)
            const field = createField()
            openPicker(field)
            keyClick(Qt.Key_Right) // backwards in right-to-left
            keyClick(Qt.Key_Return)
            compare(field.typedText, "09/01/2026")
        }

        function test_pageDownChangesMonth() {
            const field = createField()
            openPicker(field)
            keyClick(Qt.Key_PageDown)
            compare(field.picker.month, 1)
            keyClick(Qt.Key_Return)
            compare(field.typedText, "10/02/2026")
        }

        function test_escapeCloses() {
            const field = createField()
            openPicker(field)
            keyClick(Qt.Key_Escape)
            tryCompare(field.picker, "visible", false)
            compare(field.typedText, "10/01/2026")
        }

        function test_yearViewJumps() {
            const field = createField()
            openPicker(field)
            field.picker.yearMode = true
            compare(field.picker.firstYearShown, 2016)
            field.picker.year -= 12
            compare(field.picker.firstYearShown, 2004)
        }

        function test_pickingKeepsBinding() {
            const field = createField()
            openPicker(field)
            field.pick(new Date(2026, 4, 3))
            compare(field.typedText, "03/05/2026")
            // The text still follows its binding afterwards (e.g. "Discard changes").
            root.boundText = "01/01/2027"
            compare(field.typedText, "01/01/2027")
        }

        function createEmptyField() {
            root.boundText = ""
            const field = createField()
            field.forceActiveFocus()
            tryCompare(field, "activeFocus", true)
            return field
        }

        function type(keys) {
            for (const key of keys)
                keyClick(key)
        }

        function test_showsBoundText() {
            const field = createField()
            compare(field.day, "10")
            compare(field.month, "01")
            compare(field.year, "2026")
            root.boundText = "05/MM/YYYY"
            compare(field.typedText, "05/MM/YYYY")
            root.boundText = "2026-01-10"
            compare(field.typedText, "")
        }

        function test_typingMovesThroughTheParts() {
            const field = createEmptyField()
            const spy = createTemporaryObject(spyComponent, root, { target: field, signalName: "edited" })
            compare(field.part, 0)
            type("16")
            compare(field.part, 1)
            compare(spy.signalArguments[spy.count - 1][0], "16/MM/YYYY")
            type("11")
            compare(field.part, 2)
            type("2026")
            compare(field.part, 2)
            compare(spy.signalArguments[spy.count - 1][0], "16/11/2026")
            verify(field.parsedDate() !== null)
        }

        function test_digitsThatCannotStartATwoDigitValueMoveOn() {
            const field = createEmptyField()
            type("4")
            compare(field.part, 1)
            type("3")
            compare(field.part, 2)
            compare(field.typedText, "04/03/YYYY")
        }

        function test_clampsTwoDigitValues() {
            const field = createEmptyField()
            type("39")
            compare(field.day, "31")
            type("00")
            compare(field.month, "1")
        }

        function test_separatorFinishesAPart() {
            const field = createEmptyField()
            type("1/2/")
            compare(field.typedText, "01/02/YYYY")
            compare(field.part, 2)
        }

        function test_arabicDigits() {
            // QtTest cannot send non-Latin key presses: check the key reading alone.
            const field = createField()
            compare(field.digitOf({ key: 0, text: "\u0663" }), 3)
            compare(field.digitOf({ key: 0, text: "\u06F7" }), 7)
            compare(field.digitOf({ key: Qt.Key_5, text: "5" }), 5)
            compare(field.digitOf({ key: Qt.Key_A, text: "a" }), -1)
        }

        function test_clickSelectsAPart() {
            const field = createField()
            const month = findChild(field, "datePart1")
            mouseClick(month)
            verify(field.activeFocus)
            compare(field.part, 1)
            type("7")
            compare(field.typedText, "10/07/2026")
            compare(field.part, 2)
            mouseClick(findChild(field, "datePart2"))
            type("2027")
            compare(field.typedText, "10/07/2027")
        }

        function test_arrowsAndBackspace() {
            const field = createField()
            mouseClick(findChild(field, "datePart0"))
            keyClick(Qt.Key_Up)
            compare(field.day, "11")
            keyClick(Qt.Key_Right)
            keyClick(Qt.Key_Down)
            compare(field.month, "12") // wraps
            keyClick(Qt.Key_Backspace)
            compare(field.typedText, "11/MM/2026")
            keyClick(Qt.Key_Backspace)
            compare(field.part, 0)
            keyClick(Qt.Key_End)
            keyClick(Qt.Key_Delete)
            compare(field.typedText, "11/MM/YYYY")
        }

        function test_tabGoesThroughTheParts() {
            const field = createEmptyField()
            keyClick(Qt.Key_Tab)
            compare(field.part, 1)
            keyClick(Qt.Key_Tab)
            compare(field.part, 2)
            keyClick(Qt.Key_Backtab)
            compare(field.part, 1)
        }

        function test_altDownOpensTheCalendar() {
            const field = createEmptyField()
            keyClick(Qt.Key_Down, Qt.AltModifier)
            tryCompare(field.picker, "opened", true)
        }
    }
}

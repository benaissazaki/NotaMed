import QtQuick
import Cabinet.Theme

// Amount: the number in Fraunces with tabular figures, then the currency in a muted tone
// (CurrencyLabel): "1 284 500,00 DA", "1 284 500,00 د.ج", "1 200,00 EUR". In Arabic the
// pair mirrors, so the amount is read first. Grouping and decimals follow French usage
// (spaces, comma) in every language: change the locale below for another market.
Row {
    id: root

    property real amount: 0
    property string currency: Theme.currency.code
    property bool showCentimes: true
    property alias font: number.font
    property alias color: number.color
    property color currencyColor: Theme.color.inkMuted

    spacing: number.font.pixelSize * 0.22

    Text {
        id: number
        // Isolated left to right, so a minus sign stays in front in Arabic.
        text: String.fromCharCode(0x2066)
              + root.amount.toLocaleString(Qt.locale("fr_FR"), "f", root.showCentimes ? 2 : 0)
                    .replace(/[  ]/g, " ")
              + String.fromCharCode(0x2069)
        font: Theme.font.figureLarge
        color: Theme.color.ink
    }

    CurrencyLabel {
        anchors.baseline: number.baseline
        currency: root.currency
        baseFont: number.font
        color: root.currencyColor
    }
}

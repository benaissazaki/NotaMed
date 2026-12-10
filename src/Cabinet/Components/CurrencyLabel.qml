import QtQuick
import Cabinet.Theme

// A currency as shown next to an amount: its local symbol from Theme.currency ("DA", "€"),
// in Arabic script in an Arabic interface ("د.ج"), or its ISO code. Fraunces has no
// Arabic letters, so Arabic symbols use Amiri, scaled by `arabicScale` to match the
// amount's figures.
Text {
    id: root

    property string currency: Theme.currency.code
    // The font of the amount it goes with.
    property font baseFont: Theme.font.body
    property real arabicScale: 0.8

    readonly property var symbols: Theme.currency.symbols[currency] ?? [currency, currency]
    readonly property bool arabic: Theme.rightToLeft && /[\u0600-\u06FF]/.test(symbols[1])

    text: Theme.rightToLeft ? symbols[1] : symbols[0]
    font.family: arabic ? Theme.family.arabicDisplay : baseFont.family
    font.pixelSize: baseFont.pixelSize * (arabic ? arabicScale : 1)
    font.weight: baseFont.weight
    color: Theme.color.inkMuted
}

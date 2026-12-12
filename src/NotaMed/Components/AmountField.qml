import QtQuick
import NotaMed.Theme

// An amount typed with "," or "." for decimals, its currency symbol at the end.
TextInputField {
    id: root

    property string currency: Theme.currency.code
    readonly property int suffixSpace: currencyLabel.implicitWidth + 2 * Theme.spacing.md

    placeholderText: "0,00"
    inputMethodHints: Qt.ImhFormattedNumbersOnly
    rightPadding: Theme.rightToLeft ? Theme.spacing.md + 2 : suffixSpace
    leftPadding: Theme.rightToLeft ? suffixSpace : Theme.spacing.md + 2

    CurrencyLabel {
        id: currencyLabel
        currency: root.currency
        arabicScale: 1
        anchors.right: parent.right
        anchors.rightMargin: Theme.spacing.md
        anchors.verticalCenter: parent.verticalCenter
    }
}

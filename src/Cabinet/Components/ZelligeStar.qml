import QtQuick
import Cabinet.Theme

// The 8-point zellige star, Casbah's signature. Meant for hero surfaces only.
Image {
    source: Theme.asset.zelligeStar
    sourceSize: Qt.size(width, height)
    opacity: Theme.asset.zelligeOpacity
    fillMode: Image.PreserveAspectFit
    smooth: true
}

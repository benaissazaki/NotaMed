import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Cabinet.Theme
import Cabinet.Components
import Cabinet.App

// First screen: the brand appears around a slowly settling zellige star,
// then the language choice and the call to action.
Page {
    id: page

    signal started()

    background: Rectangle {
        color: Theme.color.hero
    }

    ZelligeStar {
        id: star
        width: Math.min(page.width, page.height) * 1.15
        height: width
        anchors.centerIn: parent
        anchors.horizontalCenterOffset: page.width * 0.28 * (page.mirrored ? -1 : 1)
        opacity: 0
        scale: 0.7
        rotation: -25
    }

    // Slow continuous turn once the intro is done.
    RotationAnimator {
        id: drift
        target: star
        from: 0
        to: 360
        duration: 240000
        loops: Animation.Infinite
    }

    ColumnLayout {
        id: content
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.leftMargin: Math.max(Theme.spacing.xxxl, page.width * 0.09)
        width: Math.min(560, page.width - 2 * anchors.leftMargin)
        spacing: 0

        BrandMark {
            size: 88 // matches the name below
            Layout.bottomMargin: Theme.spacing.lg
            opacity: brand.opacity
            transform: Translate { y: brandShift.y }
        }

        Text {
            id: brand
            text: Theme.brand.name
            font.family: Theme.family.serif
            font.pixelSize: 88
            font.weight: Font.Normal
            color: Theme.color.heroInk
            opacity: 0
            Layout.alignment: Qt.AlignLeft
            transform: Translate { id: brandShift; y: 28 }
        }

        Text {
            id: brandArabic
            visible: text.length > 0
            text: Theme.brand.secondName
            font.family: Theme.family.arabicDisplay
            font.pixelSize: 56
            color: Theme.color.brass
            opacity: 0
            Layout.alignment: Qt.AlignLeft
            Layout.topMargin: -Theme.spacing.md
        }

        Text {
            id: tagline
            Layout.fillWidth: true
            Layout.topMargin: Theme.spacing.xl
            text: qsTr("A calm place for your work. Everything stays on this computer.")
            font.family: Theme.family.body
            font.pixelSize: 18
            lineHeight: Theme.lineHeight.body
            color: Theme.color.heroInkMuted
            wrapMode: Text.Wrap
            opacity: 0
            transform: Translate { id: taglineShift; y: 16 }
        }

        ColumnLayout {
            id: actions
            Layout.topMargin: Theme.spacing.xxxl
            spacing: Theme.spacing.xl
            opacity: 0
            transform: Translate { id: actionsShift; y: 16 }

            Button {
                text: qsTr("Get started")
                palette.button: Theme.color.sidebarSelected
                palette.buttonText: Theme.color.sidebarSelectedInk
                font: Theme.font.label
                implicitHeight: 52
                leftPadding: Theme.spacing.xxl
                rightPadding: Theme.spacing.xxl
                onClicked: page.started()
                focus: true
            }
        }
    }

    // Intro: the star settles, then the brand, the tagline and the actions rise in.
    SequentialAnimation {
        running: true

        ParallelAnimation {
            NumberAnimation { target: star; property: "opacity"; to: Theme.asset.zelligeOpacity; duration: 1400; easing.type: Easing.OutCubic }
            NumberAnimation { target: star; property: "scale"; to: 1; duration: 1600; easing.type: Easing.OutCubic }
            NumberAnimation { target: star; property: "rotation"; to: 0; duration: 1800; easing.type: Easing.OutCubic }

            SequentialAnimation {
                PauseAnimation { duration: 350 }
                ParallelAnimation {
                    NumberAnimation { target: brand; property: "opacity"; to: 1; duration: 700; easing.type: Easing.OutCubic }
                    NumberAnimation { target: brandShift; property: "y"; to: 0; duration: 900; easing.type: Easing.OutCubic }
                }
            }
            SequentialAnimation {
                PauseAnimation { duration: 650 }
                NumberAnimation { target: brandArabic; property: "opacity"; to: 1; duration: 700; easing.type: Easing.OutCubic }
            }
            SequentialAnimation {
                PauseAnimation { duration: 950 }
                ParallelAnimation {
                    NumberAnimation { target: tagline; property: "opacity"; to: 1; duration: 700; easing.type: Easing.OutCubic }
                    NumberAnimation { target: taglineShift; property: "y"; to: 0; duration: 800; easing.type: Easing.OutCubic }
                }
            }
            SequentialAnimation {
                PauseAnimation { duration: 1250 }
                ParallelAnimation {
                    NumberAnimation { target: actions; property: "opacity"; to: 1; duration: 600; easing.type: Easing.OutCubic }
                    NumberAnimation { target: actionsShift; property: "y"; to: 0; duration: 700; easing.type: Easing.OutCubic }
                }
            }
        }

        ScriptAction { script: drift.start() }
    }
}

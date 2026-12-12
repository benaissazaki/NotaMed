import QtQuick
import QtTest
import NotaMed.Theme

TestCase {
    id: testCase
    name: "Theme"

    // WCAG relative luminance and contrast ratio.
    function luminance(c) {
        function channel(v) {
            return v <= 0.03928 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4)
        }
        return 0.2126 * channel(c.r) + 0.7152 * channel(c.g) + 0.0722 * channel(c.b)
    }

    function contrast(a, b) {
        const la = luminance(a)
        const lb = luminance(b)
        return (Math.max(la, lb) + 0.05) / (Math.min(la, lb) + 0.05)
    }

    // Text/background pairs that must be readable (WCAG AA: 4.5:1).
    function readablePairs() {
        const c = Theme.color
        const s = Theme.status
        return [
            ["ink on background", c.ink, c.background],
            ["ink on surface", c.ink, c.surface],
            ["ink on surfaceSubtle", c.ink, c.surfaceSubtle],
            ["inkMuted on background", c.inkMuted, c.background],
            ["inkMuted on surface", c.inkMuted, c.surface],
            ["primary on surface", c.primary, c.surface],
            ["primaryInk on primary", c.primaryInk, c.primary],
            ["primaryInk on primaryPressed", c.primaryInk, c.primaryPressed],
            ["dangerInk on danger", c.dangerInk, c.danger],
            ["danger on surface", c.danger, c.surface],
            ["sidebarInk on sidebar", c.sidebarInk, c.sidebar],
            ["sidebarInkMuted on sidebar", c.sidebarInkMuted, c.sidebar],
            ["sidebarSelectedInk on sidebarSelected", c.sidebarSelectedInk, c.sidebarSelected],
            ["heroInk on hero", c.heroInk, c.hero],
            ["heroInkMuted on hero", c.heroInkMuted, c.hero],
            ["success", s.success.ink, s.success.background],
            ["warning", s.warning.ink, s.warning.background],
            ["danger badge", s.danger.ink, s.danger.background],
            ["neutral", s.neutral.ink, s.neutral.background],
            ["info", s.info.ink, s.info.background]
        ]
    }

    function cleanup() {
        Theme.dark = false
        testHelper.setRightToLeft(false)
    }

    function test_fontsAreBundled() {
        const loaders = [Theme.frauncesLoader, Theme.frauncesItalicLoader, Theme.interLoader,
                         Theme.amiriLoader, Theme.amiriBoldLoader, Theme.plexArabicLoader,
                         Theme.plexArabicMediumLoader, Theme.plexArabicSemiBoldLoader,
                         Theme.plexArabicBoldLoader]
        for (const loader of loaders)
            tryCompare(loader, "status", FontLoader.Ready, 5000, loader.source)

        compare(Theme.family.serif, "Fraunces")
        compare(Theme.family.sans, "Inter")
        compare(Theme.family.arabicDisplay, "Amiri")
        compare(Theme.family.arabicSans, "IBM Plex Sans Arabic")
    }

    function test_latinTypographyByDefault() {
        compare(Theme.rightToLeft, false)
        compare(Theme.font.display.family, "Fraunces")
        compare(Theme.font.body.family, "Inter")
        compare(Theme.font.figure.family, "Fraunces")
    }

    function test_arabicTypographyWhenRightToLeft() {
        testHelper.setRightToLeft(true)
        tryCompare(Theme, "rightToLeft", true)
        compare(Theme.font.display.family, "Amiri")
        compare(Theme.font.title.family, "Amiri")
        compare(Theme.font.body.family, "IBM Plex Sans Arabic")
        compare(Theme.font.label.family, "IBM Plex Sans Arabic")
        // Amounts keep Fraunces in every language.
        compare(Theme.font.figure.family, "Fraunces")
        verify(Theme.lineHeight.body > 1.6)

        testHelper.setRightToLeft(false)
        tryCompare(Theme, "rightToLeft", false)
        compare(Theme.font.body.family, "Inter")
    }

    function test_darkModeSwitchesColors() {
        Theme.dark = false
        const lightBackground = Qt.color(Theme.color.background)
        Theme.dark = true
        verify(!Qt.colorEqual(Theme.color.background, lightBackground))
        verify(luminance(Theme.color.background) < luminance(Theme.color.ink),
               "dark mode has light text on a dark background")
    }

    function test_textIsReadable_data() {
        return [{ tag: "light", dark: false }, { tag: "dark", dark: true }]
    }

    function test_textIsReadable(data) {
        Theme.dark = data.dark
        for (const [label, ink, background] of readablePairs()) {
            const ratio = contrast(ink, background)
            verify(ratio >= 4.5, label + " contrast " + ratio.toFixed(2) + " < 4.5")
        }
    }

    function test_zelligeAssetIsEmbedded() {
        const image = createTemporaryObject(imageComponent, testCase)
        tryCompare(image, "status", Image.Ready, 5000)
    }

    Component {
        id: imageComponent
        Image {
            source: Theme.asset.zelligeStar
            sourceSize: Qt.size(64, 64)
        }
    }
}

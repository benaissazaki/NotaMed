pragma ComponentBehavior: Bound
pragma Singleton

import QtQuick

// Casbah design tokens: whitewashed lime surfaces, Casbah-door blue, a touch of brass.
// Pages, components and the control style use these tokens, never literal values.
//
// Rules of the theme:
//  - one `color.hero` surface per screen, carrying the zellige star at low opacity;
//  - brass is decoration and progress only, never text on a light background;
//  - amounts always use `font.figure*` (Fraunces), in every language;
//  - hairline borders; shadows only on floating layers (menus, dialogs).
//
// Token groups are typed inline components so qmllint and the QML compiler can
// check every `Theme.<group>.<token>` access.
// Note: QML reads any name starting with "on" + capital letter as a signal
// handler, so text-on-color tokens are named `<surface>Ink`, never `on<Surface>`.
QtObject {
    id: theme

    // Follows the system color scheme unless the application overrides it.
    property bool dark: Qt.styleHints.colorScheme === Qt.ColorScheme.Dark

    // Arabic typography is used when the UI is right-to-left.
    readonly property bool rightToLeft: Qt.application.layoutDirection === Qt.RightToLeft

    // ---------------------------------------------------------------- color
    component Colors: QtObject {
        // Surfaces
        readonly property color background: theme.dark ? "#0E1420" : "#F4F1EA"
        readonly property color surface: theme.dark ? "#151D2C" : "#FFFDF8"
        readonly property color surfaceSubtle: theme.dark ? "#1B2536" : "#ECE6DA"
        readonly property color surfaceHover: theme.dark ? "#1B2536" : "#F7F3EC"
        readonly property color border: theme.dark ? "#263248" : "#E4DED2"
        readonly property color borderStrong: theme.dark ? "#34415A" : "#D6CFC1"
        readonly property color divider: theme.dark ? "#1F293B" : "#ECE6DA"

        // Text
        readonly property color ink: theme.dark ? "#ECE7DC" : "#1B2433"
        readonly property color inkMuted: theme.dark ? "#A3ABBC" : "#5B6472"
        readonly property color inkDisabled: theme.dark ? "#6B7486" : "#8C93A0"
        // Hints inside empty fields: lighter than muted text so they never read as values.
        readonly property color placeholder: theme.dark ? "#6B7486" : "#9AA0AB"

        // Primary: Casbah blue
        readonly property color primary: theme.dark ? "#7FA6DD" : "#1D4E89"
        readonly property color primaryPressed: theme.dark ? "#6890CC" : "#163C6A"
        readonly property color primarySubtle: theme.dark ? "#1D2E49" : "#E1E8F2"
        readonly property color primaryInk: theme.dark ? "#0E1420" : "#FFFFFF"

        // Brass: decoration and progress only
        readonly property color brass: theme.dark ? "#D4AF6A" : "#C9A25A"

        // Danger actions (e.g. delete)
        readonly property color danger: theme.dark ? "#E58A7B" : "#A63A2B"
        readonly property color dangerPressed: theme.dark ? "#D97564" : "#8A2F22"
        readonly property color dangerInk: theme.dark ? "#0E1420" : "#FFFFFF"

        // Navigation sidebar
        readonly property color sidebar: theme.dark ? "#0A0F18" : "#1B2433"
        readonly property color sidebarInk: theme.dark ? "#D9D4C8" : "#E9E4D8"
        readonly property color sidebarInkMuted: theme.dark ? "#A3ABBC" : "#A9B1C2"
        readonly property color sidebarBorder: theme.dark ? "#263248" : "#34405A"
        readonly property color sidebarSelected: theme.dark ? "#ECE7DC" : "#F4F1EA"
        readonly property color sidebarSelectedInk: theme.dark ? "#0E1420" : "#1B2433"

        // Hero surface (one per screen)
        readonly property color hero: theme.dark ? "#1C3F70" : "#1D4E89"
        readonly property color heroInk: "#FFFFFF"
        readonly property color heroInkMuted: "#C9D6EA"
        readonly property color heroTrack: Qt.rgba(1, 1, 1, 0.2)

        readonly property color focusRing: theme.dark ? "#2C4670" : "#E1E8F2"
        readonly property color scrim: Qt.rgba(0.05, 0.08, 0.13, theme.dark ? 0.6 : 0.4)
        readonly property color shadow: Qt.rgba(0.06, 0.09, 0.13, theme.dark ? 0.5 : 0.12)
    }
    readonly property Colors color: Colors {}

    // Status colors for badges: background, text and indicator dot.
    component StatusColors: QtObject {
        required property color background
        required property color ink
        required property color dot
    }
    component Statuses: QtObject {
        readonly property StatusColors success: StatusColors {
            background: theme.dark ? "#183528" : "#E3EEE7"
            ink: theme.dark ? "#8FD3B4" : "#24533D"
            dot: theme.dark ? "#8FD3B4" : "#2F6B4F"
        }
        readonly property StatusColors warning: StatusColors {
            background: theme.dark ? "#3A2C14" : "#F4E8D2"
            ink: theme.dark ? "#F0C27A" : "#6E470E"
            dot: theme.dark ? "#F0C27A" : "#8A5A12"
        }
        readonly property StatusColors danger: StatusColors {
            background: theme.dark ? "#3D1D1A" : "#F6E1DC"
            ink: theme.dark ? "#F2A097" : "#8A2F22"
            dot: theme.dark ? "#F2A097" : "#A63A2B"
        }
        readonly property StatusColors neutral: StatusColors {
            background: theme.dark ? "#1F293B" : "#ECE6DA"
            ink: theme.dark ? "#C3C9D4" : "#4A5263"
            dot: "#8C93A0"
        }
        readonly property StatusColors info: StatusColors {
            background: theme.dark ? "#1D2E49" : "#E1E8F2"
            ink: theme.dark ? "#A9C4EA" : "#163C6A"
            dot: theme.dark ? "#7FA6DD" : "#1D4E89"
        }
    }
    readonly property Statuses status: Statuses {}

    // ----------------------------------------------------------- typography
    // Bundled font files (SIL Open Font License); family names come from the loaded fonts.
    readonly property FontLoader frauncesLoader: FontLoader {
        source: "qrc:/fonts/fraunces/Fraunces-Variable.ttf"
    }
    readonly property FontLoader frauncesItalicLoader: FontLoader {
        source: "qrc:/fonts/fraunces/Fraunces-Italic-Variable.ttf"
    }
    readonly property FontLoader interLoader: FontLoader {
        source: "qrc:/fonts/inter/Inter-Variable.ttf"
    }
    readonly property FontLoader amiriLoader: FontLoader {
        source: "qrc:/fonts/amiri/Amiri-Regular.ttf"
    }
    readonly property FontLoader amiriBoldLoader: FontLoader {
        source: "qrc:/fonts/amiri/Amiri-Bold.ttf"
    }
    readonly property FontLoader plexArabicLoader: FontLoader {
        source: "qrc:/fonts/ibm-plex-sans-arabic/IBMPlexSansArabic-Regular.ttf"
    }
    readonly property FontLoader plexArabicMediumLoader: FontLoader {
        source: "qrc:/fonts/ibm-plex-sans-arabic/IBMPlexSansArabic-Medium.ttf"
    }
    readonly property FontLoader plexArabicSemiBoldLoader: FontLoader {
        source: "qrc:/fonts/ibm-plex-sans-arabic/IBMPlexSansArabic-SemiBold.ttf"
    }
    readonly property FontLoader plexArabicBoldLoader: FontLoader {
        source: "qrc:/fonts/ibm-plex-sans-arabic/IBMPlexSansArabic-Bold.ttf"
    }

    component Families: QtObject {
        readonly property string serif: theme.frauncesLoader.font.family || "Fraunces"
        readonly property string sans: theme.interLoader.font.family || "Inter"
        readonly property string arabicDisplay: theme.amiriLoader.font.family || "Amiri"
        readonly property string arabicSans: theme.plexArabicLoader.font.family
                                             || "IBM Plex Sans Arabic"

        // Families for the current language
        readonly property string display: theme.rightToLeft ? arabicDisplay : serif
        readonly property string body: theme.rightToLeft ? arabicSans : sans
        // Amounts and figures: Fraunces in every language (Western digits).
        readonly property string figure: serif
    }
    readonly property Families family: Families {}

    // Line height multipliers (Text.ProportionalHeight). Arabic needs more room.
    component LineHeights: QtObject {
        readonly property real tight: 1.1
        readonly property real body: theme.rightToLeft ? 1.75 : 1.55
        readonly property real display: theme.rightToLeft ? 1.35 : 1.15
    }
    readonly property LineHeights lineHeight: LineHeights {}

    component Fonts: QtObject {
        // Headings: Fraunces in Latin, Amiri in Arabic (Amiri set slightly larger).
        readonly property font display: Qt.font({
            family: theme.family.display,
            pixelSize: theme.rightToLeft ? 44 : 40,
            weight: Font.Normal
        })
        readonly property font title: Qt.font({
            family: theme.family.display,
            pixelSize: theme.rightToLeft ? 28 : 26,
            weight: Font.Normal
        })
        readonly property font sectionTitle: Qt.font({
            family: theme.family.display,
            pixelSize: theme.rightToLeft ? 24 : 22,
            weight: Font.Normal
        })
        readonly property font brand: Qt.font({
            family: theme.family.serif,
            pixelSize: 24,
            weight: Font.DemiBold
        })

        // Interface text
        readonly property font heading: Qt.font({
            family: theme.family.body,
            pixelSize: 16,
            weight: Font.DemiBold
        })
        readonly property font body: Qt.font({
            family: theme.family.body,
            pixelSize: 14,
            weight: Font.Normal
        })
        readonly property font label: Qt.font({
            family: theme.family.body,
            pixelSize: 14,
            weight: Font.Medium
        })
        readonly property font labelSmall: Qt.font({
            family: theme.family.body,
            pixelSize: 13,
            weight: Font.Medium
        })
        readonly property font caption: Qt.font({
            family: theme.family.body,
            pixelSize: 12,
            weight: Font.Normal
        })
        readonly property font overline: Qt.font({
            family: theme.family.body,
            pixelSize: 12,
            weight: Font.Medium,
            capitalization: theme.rightToLeft ? Font.MixedCase : Font.AllUppercase,
            letterSpacing: theme.rightToLeft ? 0 : 1.2
        })

        // Amounts: Fraunces with tabular figures.
        readonly property font figureHero: Qt.font({
            family: theme.family.figure,
            pixelSize: 56,
            weight: Font.Normal,
            features: { "tnum": 1 }
        })
        readonly property font figureLarge: Qt.font({
            family: theme.family.figure,
            pixelSize: 30,
            weight: Font.Normal,
            features: { "tnum": 1 }
        })
        readonly property font figure: Qt.font({
            family: theme.family.figure,
            pixelSize: 19,
            weight: Font.Normal,
            features: { "tnum": 1 }
        })
    }
    readonly property Fonts font: Fonts {}

    // -------------------------------------------------------------- spacing
    component Spacings: QtObject {
        readonly property int xxs: 2
        readonly property int xs: 4
        readonly property int sm: 8
        readonly property int md: 12
        readonly property int lg: 16
        readonly property int xl: 24
        readonly property int xxl: 32
        readonly property int xxxl: 48
        readonly property int page: 40 // page padding on desktop
    }
    readonly property Spacings spacing: Spacings {}

    // --------------------------------------------------------------- radius
    component Radii: QtObject {
        readonly property int xs: 4     // highlights inside a field
        readonly property int sm: 8
        readonly property int md: 12    // inputs
        readonly property int lg: 16    // small panels
        readonly property int xl: 24    // cards
        readonly property int pill: 999 // buttons, navigation, badges
    }
    readonly property Radii radius: Radii {}

    // ---------------------------------------------------------------- sizes
    component Sizes: QtObject {
        readonly property int control: 44        // buttons, inputs: touch-friendly
        readonly property int controlCompact: 34 // segmented items
        readonly property int navItem: 40
        readonly property int badge: 26
        readonly property int icon: 18
        readonly property int sidebar: 248
        readonly property int border: 1
        readonly property int focusBorder: 2
        readonly property int focusRing: 4
    }
    readonly property Sizes size: Sizes {}

    // --------------------------------------------------------------- motion
    component Motion: QtObject {
        readonly property int fast: 120   // hover, press
        readonly property int normal: 200 // panels, pages
        readonly property int slow: 320   // large transitions
        readonly property int easing: Easing.OutCubic
    }
    readonly property Motion motion: Motion {}

    // --------------------------------------------------------------- assets
    component Assets: QtObject {
        // White 8-point zellige star; use on hero surfaces at `zelligeOpacity`.
        readonly property url zelligeStar: "qrc:/images/zellige-star.svg"
        readonly property real zelligeOpacity: 0.18
        // The NotaMed mark (tools/logo/): the full one from 48 px, the simplified one below.
        readonly property url mark: "qrc:/images/app-mark.svg"
        readonly property url markSmall: "qrc:/images/app-mark-small.svg"
    }
    readonly property Assets asset: Assets {}

    // ------------------------------------------------------------- currency
    component Currency: QtObject {
        // The app's main currency (ISO 4217), the default of AmountText and AmountField.
        readonly property string code: "DZD"
        // Local symbols, Latin and Arabic script; other currencies show their ISO code.
        readonly property var symbols: ({
            "DZD": ["DA", "د.ج"],
            "MAD": ["DH", "د.م."],
            "TND": ["DT", "د.ت"],
            "EUR": ["€", "€"],
            "USD": ["$", "$"]
        })
    }
    readonly property Currency currency: Currency {}

    // ---------------------------------------------------------------- brand
    component Brand: QtObject {
        readonly property string name: "NotaMed"
        // The name in a second script, shown in brass under it ("" for none).
        readonly property string secondName: ""
        // Whom the doctor contacts when something is wrong.
        readonly property string supportPhone: "0553 41 04 34"
        readonly property string supportEmail: "zakben45@gmail.com"
    }
    readonly property Brand brand: Brand {}
}

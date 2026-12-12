import QtQuick
import QtQuick.Shapes
import NotaMed.Theme

// Line icon drawn from vector paths (24×24 grid), colorable and crisp at any size.
// Directional icons (arrows) mirror in right-to-left layouts.
Item {
    id: root

    property string name
    property color color: Theme.color.ink
    property real size: Theme.size.icon
    property real strokeWidth: 1.8

    readonly property var paths: ({
        dashboard: "M4 3h5a1 1 0 0 1 1 1v7a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1V4a1 1 0 0 1 1-1z M15 3h5a1 1 0 0 1 1 1v3a1 1 0 0 1-1 1h-5a1 1 0 0 1-1-1V4a1 1 0 0 1 1-1z M15 12h5a1 1 0 0 1 1 1v7a1 1 0 0 1-1 1h-5a1 1 0 0 1-1-1v-7a1 1 0 0 1 1-1z M4 16h5a1 1 0 0 1 1 1v3a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1v-3a1 1 0 0 1 1-1z",
        home: "M3 11.5l9-8 9 8 M5.5 9.5V20a1 1 0 0 0 1 1h11a1 1 0 0 0 1-1V9.5 M10 21v-6h4v6",
        invoices: "M6 3h9l4 4v13a1 1 0 0 1-1 1H6a1 1 0 0 1-1-1V4a1 1 0 0 1 1-1z M15 3v4h4 M9 12h7 M9 16h7",
        clients: "M9 4a4 4 0 1 1 0 8a4 4 0 1 1 0-8z M2 21c0-4 3-6 7-6s7 2 7 6 M16 4.5a3.5 3.5 0 0 1 0 7 M22 21c0-3-2-5-4.5-5.6",
        expenses: "M4 6h16a1 1 0 0 1 1 1v11a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1V7a1 1 0 0 1 1-1z M3 10h18 M7 15h4",
        declarations: "M5 4h14a1 1 0 0 1 1 1v15a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1V5a1 1 0 0 1 1-1z M8 2v4 M16 2v4 M4 10h16",
        profile: "M12 4a4 4 0 1 1 0 8a4 4 0 1 1 0-8z M4 21c0-4 4-6 8-6s8 2 8 6",
        card: "M4 5h16a1 1 0 0 1 1 1v12a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1V6a1 1 0 0 1 1-1z M7 15h4 M7 10h3 M14 10h3",
        plus: "M12 5v14 M5 12h14",
        close: "M6.5 6.5l11 11 M17.5 6.5l-11 11",
        arrow: "M5 12h14 M13 6l6 6-6 6",
        warning: "M12 3.5l9 15.5H3z M12 10v4 M12 16.8v.2",
        check: "M5 12.5l4.5 4.5L19 7.5",
        calendar: "M5 4h14a1 1 0 0 1 1 1v15a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1V5a1 1 0 0 1 1-1z M8 2v4 M16 2v4 M4 10h16 M8 14h2 M14 14h2 M8 17.5h2",
        chevron: "M9.5 6l6 6-6 6",
        settings: "M12 8.5a3.5 3.5 0 1 1 0 7a3.5 3.5 0 1 1 0-7z M19.4 13.5a7.6 7.6 0 0 0 0-3l2-1.6-2-3.4-2.4 1a7.5 7.5 0 0 0-2.6-1.5L14 2.5h-4l-.4 2.5A7.5 7.5 0 0 0 7 6.5l-2.4-1-2 3.4 2 1.6a7.6 7.6 0 0 0 0 3l-2 1.6 2 3.4 2.4-1a7.5 7.5 0 0 0 2.6 1.5l.4 2.5h4l.4-2.5a7.5 7.5 0 0 0 2.6-1.5l2.4 1 2-3.4z",
        search: "M11 4a7 7 0 1 1 0 14a7 7 0 1 1 0-14z M20.5 20.5l-4.5-4.5",
        medication: "M2.5 14.5l12-12a4.95 4.95 0 0 1 7 7l-12 12a4.95 4.95 0 0 1-7-7z M8.5 8.5l7 7",
        attachment: "M20 11.5l-8 8a5 5 0 0 1-7-7l8.5-8.5a3.5 3.5 0 0 1 5 5l-8.5 8.5a2 2 0 0 1-3-3l7.5-7.5"
    })
    // Pointing "forward": flipped in right-to-left layouts.
    readonly property bool directional: name === "arrow" || name === "chevron"

    implicitWidth: size
    implicitHeight: size

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        transform: Scale {
            origin.x: root.width / 2
            xScale: root.directional && root.LayoutMirroring.enabled ? -1 : 1
        }

        ShapePath {
            scale: Qt.size(root.size / 24, root.size / 24)
            strokeColor: root.color
            strokeWidth: root.strokeWidth
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            PathSvg {
                path: root.paths[root.name] ?? ""
            }
        }
    }
}

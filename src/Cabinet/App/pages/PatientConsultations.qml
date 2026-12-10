pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Cabinet.Theme
import Cabinet.Components
import Cabinet.App

// A patient's consultations, newest first. A click (or Tab then Enter) opens one.
ScrollView {
    id: root

    required property ConsultationListModel model

    signal openRequested(string id)

    contentWidth: availableWidth
    clip: true

    ColumnLayout {
        width: Math.min(760, root.availableWidth - 2 * Theme.spacing.page)
        x: (root.availableWidth - width) / 2
        spacing: Theme.spacing.xl

        Item { Layout.preferredHeight: Theme.spacing.xs }

        Card {
            Layout.fillWidth: true

            ColumnLayout {
                width: parent.width
                spacing: 0

                Text {
                    Layout.fillWidth: true
                    visible: root.model.count === 0
                    text: qsTr("No consultations yet. Add one with the “New consultation” button.")
                    font: Theme.font.body
                    color: Theme.color.inkMuted
                    wrapMode: Text.Wrap
                }

                Repeater {
                    model: root.model

                    delegate: ItemDelegate {
                        id: consultation

                        required property int index
                        required property string consultationId
                        required property string date
                        required property string diseases
                        required property string symptoms
                        required property string medications

                        Layout.fillWidth: true
                        implicitHeight: 64
                        leftPadding: Theme.spacing.md
                        rightPadding: Theme.spacing.md
                        hoverEnabled: true
                        focusPolicy: Qt.TabFocus
                        onClicked: root.openRequested(consultationId)
                        Keys.onReturnPressed: root.openRequested(consultationId)
                        Keys.onEnterPressed: root.openRequested(consultationId)

                        contentItem: RowLayout {
                            spacing: Theme.spacing.lg

                            Text {
                                Layout.preferredWidth: 96
                                text: consultation.date
                                font: Theme.font.label
                                color: Theme.color.ink
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: Theme.spacing.xxs

                                Text {
                                    Layout.fillWidth: true
                                    text: consultation.diseases || consultation.symptoms
                                          || qsTr("No diagnosis written")
                                    font: Theme.font.body
                                    color: consultation.diseases || consultation.symptoms
                                           ? Theme.color.ink : Theme.color.inkMuted
                                    elide: Text.ElideRight
                                }
                                Text {
                                    Layout.fillWidth: true
                                    visible: text.length > 0
                                    text: consultation.medications
                                    font: Theme.font.caption
                                    color: Theme.color.inkMuted
                                    elide: Text.ElideRight
                                }
                            }
                            Icon {
                                name: "chevron"
                                color: consultation.hovered || consultation.activeFocus
                                       ? Theme.color.primary : Theme.color.inkDisabled
                            }
                        }

                        background: Rectangle {
                            radius: Theme.radius.sm
                            color: consultation.hovered ? Theme.color.surfaceHover : "transparent"
                            border.width: consultation.activeFocus ? Theme.size.focusBorder : 0
                            border.color: Theme.color.primary

                            // Separator between consultations.
                            Rectangle {
                                visible: consultation.index > 0 && !consultation.activeFocus
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.top: parent.top
                                height: Theme.size.border
                                color: Theme.color.divider
                            }
                        }
                    }
                }
            }
        }

        Item { Layout.preferredHeight: Theme.spacing.xl }
    }
}

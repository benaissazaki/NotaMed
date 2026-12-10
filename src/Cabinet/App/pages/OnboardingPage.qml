pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Cabinet.Theme
import Cabinet.Components
import Cabinet.App

// First run, in steps, with a blue hero panel showing the progress. Each step is an item
// in the StackLayout below, with its title in `steps`; a step can expose `valid()` to
// stop the user going on. Ask only what the app needs to start.
Page {
    id: page

    signal backToWelcome()
    signal finished()

    property int step: 0
    readonly property bool lastStep: step === steps.length - 1

    readonly property var steps: [
        { title: qsTr("Getting started"), subtitle: qsTr("A few things before you begin") }
    ]

    function next() {
        const current = stepStack.children[step]
        if (current && typeof current.valid === "function" && !current.valid())
            return
        if (lastStep)
            page.finished()
        else
            step += 1
    }

    function back() {
        if (step === 0)
            page.backToWelcome()
        else
            step -= 1
    }

    background: Rectangle {
        color: Theme.color.background
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // Hero side panel.
        Rectangle {
            id: hero
            Layout.fillHeight: true
            Layout.preferredWidth: Math.min(400, page.width * 0.34)
            visible: page.width >= 900
            color: Theme.color.hero
            clip: true

            ZelligeStar {
                width: hero.width * 1.4
                height: width
                x: hero.width * 0.25
                y: hero.height - height * 0.62
            }

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.spacing.page
                spacing: Theme.spacing.xxxl

                RowLayout {
                    spacing: Theme.spacing.md
                    BrandMark {}
                    Text {
                        text: Theme.brand.name
                        font: Theme.font.brand
                        color: Theme.color.heroInk
                    }
                    Text {
                        visible: text.length > 0
                        text: Theme.brand.secondName
                        font.family: Theme.family.arabicDisplay
                        font.pixelSize: 24
                        color: Theme.color.brass
                    }
                }

                StepIndicator {
                    Layout.fillWidth: true
                    steps: page.steps
                    current: page.step
                }

                Item { Layout.fillHeight: true }

                Text {
                    Layout.fillWidth: true
                    text: qsTr("You can change all of this later in Settings.")
                    font: Theme.font.caption
                    lineHeight: Theme.lineHeight.body
                    color: Theme.color.heroInkMuted
                    wrapMode: Text.Wrap
                }
            }
        }

        // Form.
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            ScrollView {
                id: scroll
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: availableWidth
                clip: true

                ColumnLayout {
                    width: Math.min(560, scroll.availableWidth - 2 * Theme.spacing.page)
                    x: (scroll.availableWidth - width) / 2
                    spacing: Theme.spacing.xl

                    Item { Layout.preferredHeight: Theme.spacing.xxl }

                    ColumnLayout {
                        spacing: Theme.spacing.xs
                        Text {
                            text: qsTr("Step %1 of %2").arg(page.step + 1).arg(page.steps.length)
                            font: Theme.font.overline
                            color: Theme.color.inkMuted
                        }
                        Text {
                            Layout.fillWidth: true
                            text: page.steps[page.step].title
                            font: Theme.font.display
                            lineHeight: Theme.lineHeight.display
                            color: Theme.color.ink
                            wrapMode: Text.Wrap
                        }
                        Text {
                            Layout.fillWidth: true
                            text: page.steps[page.step].subtitle
                            font: Theme.font.body
                            color: Theme.color.inkMuted
                            wrapMode: Text.Wrap
                        }
                    }

                    StackLayout {
                        id: stepStack
                        Layout.fillWidth: true
                        currentIndex: page.step

                        // Step 1: replace with the app's own first question(s).
                        ColumnLayout {
                            spacing: Theme.spacing.lg

                            FormField {
                                Layout.fillWidth: true
                                label: qsTr("Your data")
                                helper: qsTr("Everything stays on this computer, in this folder.")

                                Text {
                                    text: AppServices.filesDirectory
                                    font: Theme.font.body
                                    color: Theme.color.ink
                                    wrapMode: Text.WrapAnywhere
                                }
                            }
                        }
                    }

                    Item { Layout.preferredHeight: Theme.spacing.xl }
                }
            }

            // Footer actions.
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 80
                color: Theme.color.background

                Rectangle {
                    anchors.top: parent.top
                    width: parent.width
                    height: Theme.size.border
                    color: Theme.color.border
                }

                RowLayout {
                    anchors.verticalCenter: parent.verticalCenter
                    width: Math.min(560, parent.width - 2 * Theme.spacing.page)
                    x: (parent.width - width) / 2
                    spacing: Theme.spacing.md

                    Button {
                        text: qsTr("Back")
                        flat: true
                        onClicked: page.back()
                    }
                    Item { Layout.fillWidth: true }
                    Button {
                        text: page.lastStep ? qsTr("Finish") : qsTr("Continue")
                        highlighted: true
                        onClicked: page.next()
                    }
                }
            }
        }
    }
}

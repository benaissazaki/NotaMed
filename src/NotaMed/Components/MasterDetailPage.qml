pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import NotaMed.Theme

// A list on one side and the selected item's form on the other; narrow windows show one
// at a time. Leaving a form with unsaved changes asks first.
//
// A page puts its list panel's content as children (the default property) and its form
// in `detail`, sets `hasUnsavedChanges`, and answers loadRequested (show an item),
// newRequested (empty form) and discardRequested (drop the edits). It calls showItem()
// once a new item is saved and showNothing() once the item is deleted.
Page {
    id: page

    property string selectedId: ""
    property bool creating: false
    property bool hasUnsavedChanges: false

    property int wideWidth: 1000 // the list and the form side by side from this width
    property int listWidth: 340

    // The confirmation shown before dropping unsaved changes.
    property string discardText
    // Shown in the form's place when nothing is selected.
    property string emptyIcon
    property string emptyTitle
    property string emptyText

    default property alias listContent: listColumn.data
    property alias detail: detailHolder.data

    readonly property bool wide: width >= wideWidth
    readonly property bool showingDetail: selectedId.length > 0 || creating

    signal loadRequested(string id)
    signal newRequested()
    signal discardRequested()

    // Runs `action` now, or after confirmation when the form has unsaved changes.
    function guarded(action) {
        if (!hasUnsavedChanges) {
            action()
            return
        }
        discardDialog.pending = action
        discardDialog.open()
    }

    function select(id) {
        guarded(() => {
            page.creating = false
            page.selectedId = id
            page.loadRequested(id)
        })
    }

    function startNew() {
        guarded(() => {
            page.selectedId = ""
            page.creating = true
            page.newRequested()
        })
    }

    function closeDetail() {
        guarded(() => {
            page.selectedId = ""
            page.creating = false
            page.newRequested()
        })
    }

    function showItem(id) {
        creating = false
        selectedId = id
    }

    function showNothing() {
        creating = false
        selectedId = ""
    }

    ConfirmDialog {
        id: discardDialog
        property var pending: null
        title: qsTr("Discard unsaved changes?")
        text: page.discardText
        confirmText: qsTr("Discard")
        cancelText: qsTr("Keep editing")
        onConfirmed: {
            page.discardRequested()
            if (pending)
                pending()
            pending = null
        }
    }

    background: Rectangle {
        color: Theme.color.background
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // List panel
        Rectangle {
            Layout.fillHeight: true
            Layout.fillWidth: !page.wide
            Layout.preferredWidth: page.wide ? page.listWidth : -1
            visible: page.wide || !page.showingDetail
            color: page.wide ? Theme.color.surface : Theme.color.background

            // Divider on the panel's end edge.
            Rectangle {
                visible: page.wide
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.right: parent.right
                width: Theme.size.border
                color: Theme.color.border
            }

            ColumnLayout {
                id: listColumn
                anchors.fill: parent
                anchors.margins: Theme.spacing.xl
                spacing: Theme.spacing.lg
            }
        }

        // Detail panel
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: page.wide || page.showingDetail

            EmptyState {
                anchors.centerIn: parent
                width: Math.min(parent.width - 2 * Theme.spacing.xl, 380)
                visible: !page.showingDetail
                icon: page.emptyIcon
                title: page.emptyTitle
                text: page.emptyText
            }

            Item {
                id: detailHolder
                anchors.fill: parent
                visible: page.showingDetail
            }
        }
    }
}

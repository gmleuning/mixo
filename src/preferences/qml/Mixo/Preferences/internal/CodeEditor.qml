/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
import QtQuick
import QtQuick.Controls

import Muse.Ui
import Muse.UiComponents

//! A plain text editor with letters of equal width
FocusScope {
    id: root

    property alias text: area.text
    property alias readOnly: area.readOnly
    property alias textArea: area
    readonly property Flickable flickable: scrollView.contentItem as Flickable
    readonly property font codeFont: Qt.font({
        family: Qt.platform.os === "windows" ? "Consolas" : Qt.platform.os === "osx" ? "Menlo" : "monospace",
        pixelSize: Math.max(ui.theme.bodyFont.pixelSize - 1, 10)
    })

    property alias navigation: navCtrl

    //! Asked for with Ctrl+S
    signal saveRequested

    //! Asked for with F3
    signal findNextRequested

    function goToLine(line) {
        let position = 0
        const lines = area.text.split("\n")
        for (let i = 0; i < Math.min(line - 1, lines.length); ++i) {
            position += lines[i].length + 1
        }
        area.cursorPosition = position
        showCursorLine()
        area.forceActiveFocus()
    }

    //! With some lines above it, not at the very edge
    function showCursorLine() {
        const highest = Math.max(0, flickable.contentHeight - flickable.height)
        flickable.contentY = Math.max(0, Math.min(area.cursorRectangle.y - flickable.height / 3, highest))
    }

    //! Selects the next place with this text, from the top again after the last one
    function findNext(searched) {
        const all = area.text.toLowerCase()
        const what = searched.toLowerCase()
        let position = Boolean(what) ? all.indexOf(what, area.selectionEnd) : -1
        if (position < 0 && Boolean(what)) {
            position = all.indexOf(what)
        }
        if (position < 0) {
            return false
        }
        area.select(position, position + what.length)
        showCursorLine()
        return true
    }

    NavigationControl {
        id: navCtrl
        name: "CodeEditor"
        enabled: root.enabled && root.visible
        accessible.role: MUAccessible.EditableText
        accessible.name: qsTrc("preferences", "Text")
        accessible.visualItem: root
        onActiveChanged: {
            if (active && !area.activeFocus) {
                area.forceActiveFocus()
            }
        }
    }

    PreferencesListFrame {
        anchors.fill: parent
    }

    ScrollView {
        id: scrollView
        anchors.fill: parent
        anchors.margins: 2
        clip: true

        ScrollBar.vertical: StyledScrollBar {
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.right: parent.right
            policy: ScrollBar.AsNeeded
        }

        ScrollBar.horizontal: StyledScrollBar {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            policy: ScrollBar.AsNeeded
        }

        TextArea {
            id: area

            background: Item {}
            padding: 8
            font: root.codeFont
            color: ui.theme.fontPrimaryColor
            selectionColor: Utils.colorWithAlpha(ui.theme.accentColor, 0.5)
            selectedTextColor: ui.theme.fontPrimaryColor
            selectByMouse: true
            wrapMode: TextEdit.NoWrap
            tabStopDistance: 4 * metrics.averageCharacterWidth

            FontMetrics {
                id: metrics
                font: area.font
            }

            //! NOTE All keys are for the text, except the one that leaves it
            Keys.onShortcutOverride: function (event) {
                event.accepted = event.key !== Qt.Key_Escape
            }

            Keys.onPressed: function (event) {
                if (event.key === Qt.Key_S && (event.modifiers & Qt.ControlModifier)) {
                    root.saveRequested()
                    event.accepted = true
                } else if (event.key === Qt.Key_F3) {
                    root.findNextRequested()
                    event.accepted = true
                } else if (event.key === Qt.Key_Tab && !area.readOnly) {
                    area.insert(area.cursorPosition, "    ")
                    event.accepted = true
                }
            }

            onActiveFocusChanged: {
                if (activeFocus) {
                    navCtrl.requestActive()
                }
            }
        }
    }
}

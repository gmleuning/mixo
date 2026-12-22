/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
import QtQuick
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents

import Audacity.Preferences

//! JavaScript in the running program
ColumnLayout {
    id: root

    property NavigationSection navigationSection: null
    property int navigationOrderStart: 0

    spacing: 8

    function load() {
        if (!Boolean(outputArea.text)) {
            outputArea.text = consoleModel.help()
        }
        input.ensureActiveFocus()
    }

    ConsoleModel {
        id: consoleModel

        onOutput: function (text) {
            outputArea.text += "\n" + text
            outputArea.textArea.cursorPosition = outputArea.text.length
        }
    }

    CodeEditor {
        id: outputArea
        Layout.fillWidth: true
        Layout.fillHeight: true
        readOnly: true
        text: ""
        navigation.panel: NavigationPanel {
            name: "AdvancedConsoleOutput"
            section: root.navigationSection
            order: root.navigationOrderStart + 1
            enabled: root.visible
        }
    }

    TextInputField {
        id: input
        Layout.fillWidth: true
        hint: qsTrc("preferences", "JavaScript or a command")
        inputField.font: outputArea.codeFont
        navigation.panel: NavigationPanel {
            name: "AdvancedConsoleInput"
            section: root.navigationSection
            order: root.navigationOrderStart
            enabled: root.visible
        }

        onAccepted: {
            consoleModel.execute(inputField.text)
            clear()
            Qt.callLater(ensureActiveFocus)
        }

        Keys.onUpPressed: inputField.text = consoleModel.recall(-1)
        Keys.onDownPressed: inputField.text = consoleModel.recall(1)
    }
}

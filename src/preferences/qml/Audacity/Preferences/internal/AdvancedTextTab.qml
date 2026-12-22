/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
import QtQuick
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents

import Audacity.Preferences

//! All settings as one text, to edit, to keep and to bring to another computer
ColumnLayout {
    id: root

    property NavigationSection navigationSection: null
    property int navigationOrderStart: 0

    //! The settings were replaced, and what the pages show is out of date
    signal applied

    spacing: 8

    function load() {
        editor.text = rawModel.text()
        message.text = ""
    }

    RawSettingsModel {
        id: rawModel

        onImported: function (mistakes) {
            if (Boolean(mistakes)) {
                message.text = mistakes
            } else {
                root.applied()
            }
        }
    }

    StyledTextLabel {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.WordWrap
        text: qsTrc("preferences", "Everything that is not as it was when the program was new: values, colours, menus, archive, shortcuts and interface files. What you take out of the text goes back to its original.")
    }

    CodeEditor {
        id: editor
        Layout.fillWidth: true
        Layout.fillHeight: true
        navigation.panel: NavigationPanel {
            name: "AdvancedTextEditor"
            section: root.navigationSection
            order: root.navigationOrderStart
            enabled: root.visible
        }
        onSaveRequested: applyButton.clicked(null)
    }

    StyledTextLabel {
        id: message
        Layout.fillWidth: true
        visible: Boolean(text)
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.WordWrap
        font: ui.theme.bodyBoldFont
        text: ""
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        NavigationPanel {
            id: buttonsPanel
            name: "AdvancedTextButtons"
            section: root.navigationSection
            order: root.navigationOrderStart + 1
            enabled: root.visible
            direction: NavigationPanel.Horizontal
        }

        FlatButton {
            text: qsTrc("preferences", "Import…")
            minWidth: 80
            navigation.panel: buttonsPanel
            navigation.order: 1
            onClicked: rawModel.importFromFile()
        }

        FlatButton {
            text: qsTrc("preferences", "Export…")
            minWidth: 80
            navigation.panel: buttonsPanel
            navigation.order: 2
            onClicked: rawModel.exportToFile()
        }

        FlatButton {
            text: qsTrc("preferences", "Show the folder")
            minWidth: 80
            navigation.panel: buttonsPanel
            navigation.order: 3
            onClicked: rawModel.showFolder()
        }

        Item {
            Layout.fillWidth: true
        }

        FlatButton {
            text: qsTrc("preferences", "Read again")
            minWidth: 80
            navigation.panel: buttonsPanel
            navigation.order: 4
            onClicked: root.load()
        }

        FlatButton {
            id: applyButton
            text: qsTrc("preferences", "Apply and close")
            minWidth: 80
            navigation.panel: buttonsPanel
            navigation.order: 5
            onClicked: {
                const mistakes = rawModel.apply(editor.text)
                if (Boolean(mistakes)) {
                    message.text = mistakes
                } else {
                    root.applied()
                }
            }
        }
    }
}

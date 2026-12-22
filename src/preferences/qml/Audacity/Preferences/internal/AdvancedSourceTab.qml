/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
import QtQuick
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents

import Audacity.Preferences

//! The files that the interface is made of, with an editor
ColumnLayout {
    id: root

    property NavigationSection navigationSection: null
    property int navigationOrderStart: 0

    signal restartRequested

    spacing: 8

    readonly property bool hasStartupError: Boolean(sourceModel.startupError)

    function load() {
        sourceModel.load()

        if (hasStartupError) {
            const line = sourceModel.openStartupError()
            if (line > 0) {
                editor.goToLine(line)
            }
            message.text = sourceModel.startupError
        }
    }

    InterfaceSourceModel {
        id: sourceModel

        onCurrentFileChanged: prv.show()
    }

    QtObject {
        id: prv

        property string shownFile: ""
        property string savedText: ""
        readonly property bool isEdited: Boolean(shownFile) && editor.text !== savedText

        function show() {
            message.text = ""
            savedText = sourceModel.currentText()
            editor.text = savedText
            shownFile = sourceModel.currentFile
            editor.textArea.cursorPosition = 0
            findNext()
        }

        //! The whole text searched for, or else its first word: a file is found when all the words are in it
        function findNext() {
            const searched = sourceModel.searchText.trim()
            return editor.findNext(searched) || editor.findNext(searched.split(" ")[0])
        }

        function save() {
            const text = editor.text
            const position = editor.textArea.cursorPosition
            const place = editor.flickable.contentY
            const mistakes = sourceModel.save(text)
            if (Boolean(mistakes)) {
                message.text = mistakes
                editor.goToLine(parseInt(mistakes))
            } else {
                editor.textArea.cursorPosition = position
                editor.flickable.contentY = place
                message.text = qsTrc("preferences", "Saved. It is used from the next start of the program.")
            }
        }
    }

    StyledTextLabel {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.WordWrap
        text: sourceModel.isSuspended
              ? qsTrc("preferences", "The program could not start with your changes, so it started without them. Correct them or put the original back, then restart.")
              : qsTrc("preferences", "The source of the windows, panels and buttons (QML). Search for a text you see on the screen to find its file; F3 goes to the next place in it. Your version is kept beside the original and used from the next start. Cancel doesn't take these changes back.")
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: 12

        ColumnLayout {
            Layout.preferredWidth: 230
            Layout.maximumWidth: 230
            Layout.fillHeight: true
            spacing: 8

            NavigationPanel {
                id: filesPanel
                name: "AdvancedSourceTop"
                section: root.navigationSection
                order: root.navigationOrderStart
                enabled: root.visible
            }

            SearchField {
                Layout.fillWidth: true
                navigation.panel: filesPanel
                navigation.order: 1
                onSearchTextChanged: sourceModel.searchText = searchText
            }

            CheckBox {
                navigation.panel: filesPanel
                navigation.order: 2
                text: qsTrc("preferences", "Only changed")
                checked: sourceModel.onlyChanged
                onClicked: sourceModel.onlyChanged = !checked
            }

            PreferencesListFrame {
                Layout.fillWidth: true
                Layout.fillHeight: true

                StyledListView {
                    id: view
                    anchors.fill: parent
                    anchors.margins: 2
                    model: sourceModel

                    navigation.section: root.navigationSection
                    navigation.order: root.navigationOrderStart + 1
                    navigation.enabled: root.visible

                    delegate: ListItemBlank {
                        id: row

                        required property int index
                        required property string fileRole
                        required property string nameRole
                        required property string folderRole
                        required property bool isChangedRole

                        height: 38
                        hint: fileRole
                        isSelected: sourceModel.currentFile === fileRole
                        navigation.panel: view.navigation
                        navigation.row: index
                        navigation.accessible.name: nameRole

                        onClicked: {
                            if (prv.isEdited) {
                                message.text = qsTrc("preferences", "%1 is not saved yet. Save it or undo the changes first.").arg(prv.shownFile)
                                return
                            }
                            sourceModel.open(index)
                        }

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 12
                            spacing: 0

                            StyledTextLabel {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignLeft
                                font: row.isChangedRole ? ui.theme.bodyBoldFont : ui.theme.bodyFont
                                text: row.nameRole
                            }
                            StyledTextLabel {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignLeft
                                elide: Text.ElideLeft
                                opacity: 0.6
                                text: row.folderRole
                            }
                        }
                    }
                }
            }
        }

        CodeEditor {
            id: editor
            Layout.fillWidth: true
            Layout.fillHeight: true
            readOnly: !Boolean(prv.shownFile)
            navigation.panel: NavigationPanel {
                name: "AdvancedSourceEditor"
                section: root.navigationSection
                order: root.navigationOrderStart + 2
                enabled: root.visible
            }
            onSaveRequested: prv.save()
            onFindNextRequested: prv.findNext()
        }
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
            name: "AdvancedSourceButtons"
            section: root.navigationSection
            order: root.navigationOrderStart + 3
            enabled: root.visible
            direction: NavigationPanel.Horizontal
        }

        FlatButton {
            text: qsTrc("preferences", "Put all originals back")
            navigation.panel: buttonsPanel
            navigation.order: 1
            onClicked: {
                sourceModel.resetAll()
                prv.show()
            }
        }

        Item {
            Layout.fillWidth: true
        }

        FlatButton {
            text: qsTrc("preferences", "Original")
            minWidth: 80
            enabled: sourceModel.isCurrentChanged
            navigation.panel: buttonsPanel
            navigation.order: 2
            onClicked: sourceModel.resetCurrent()
        }

        FlatButton {
            text: qsTrc("preferences", "Undo changes")
            minWidth: 80
            enabled: prv.isEdited
            navigation.panel: buttonsPanel
            navigation.order: 3
            onClicked: prv.show()
        }

        FlatButton {
            text: qsTrc("preferences", "Save")
            minWidth: 80
            enabled: prv.isEdited
            navigation.panel: buttonsPanel
            navigation.order: 4
            onClicked: prv.save()
        }

        FlatButton {
            text: qsTrc("preferences", "Restart")
            minWidth: 80
            accentButton: sourceModel.isRestartNeeded
            navigation.panel: buttonsPanel
            navigation.order: 5
            onClicked: root.restartRequested()
        }
    }
}

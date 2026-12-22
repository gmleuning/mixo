/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
import QtQuick
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents

import Audacity.Preferences

//! Choose any command of the program, or type one with its parameters
StyledPopupView {
    id: root

    signal picked(string command)

    contentWidth: 460
    contentHeight: 420

    onOpened: {
        if (commandsModel.rowCount() === 0) {
            commandsModel.load()
        }
        searchField.ensureActiveFocus()
    }

    CommandListModel {
        id: commandsModel
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        SearchField {
            id: searchField
            Layout.fillWidth: true
            hint: qsTrc("preferences", "Search, or type a command with its parameters")
            navigation.panel: NavigationPanel {
                name: "CommandPickerSearch"
                section: root.navigationSection
                order: 1
            }
            onSearchTextChanged: commandsModel.searchText = searchText.split("?")[0]
            onAccepted: {
                const command = commandsModel.isCommand(searchText) ? searchText : commandsModel.firstCommand()
                if (command) {
                    root.picked(command)
                    root.close()
                }
            }
        }

        PreferencesListFrame {
            Layout.fillWidth: true
            Layout.fillHeight: true

            StyledListView {
                id: view
                anchors.fill: parent
                anchors.margins: 2
                model: commandsModel

                navigation.section: root.navigationSection
                navigation.order: 2

                delegate: ListItemBlank {
                    id: row

                    required property int index
                    required property string commandRole
                    required property string titleRole
                    required property int iconRole

                    height: 40
                    navigation.panel: view.navigation
                    navigation.row: index
                    navigation.accessible.name: titleRole

                    onClicked: {
                        root.picked(commandRole)
                        root.close()
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 8
                        anchors.rightMargin: 12
                        spacing: 8

                        StyledIconLabel {
                            Layout.preferredWidth: 20
                            iconCode: row.iconRole
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0

                            StyledTextLabel {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignLeft
                                text: row.titleRole
                            }
                            StyledTextLabel {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignLeft
                                opacity: 0.55
                                text: row.commandRole
                            }
                        }
                    }
                }
            }
        }
    }
}

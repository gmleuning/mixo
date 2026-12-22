/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
import QtQuick
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents

import Audacity.Preferences

PreferencesPage {
    id: root

    contentFillsAvailableHeight: true

    MenusPreferencesModel {
        id: menusModel

        onCurrentRowChanged: {
            nameField.restore()
            if (currentRow >= 0) {
                view.positionViewAtIndex(currentRow, ListView.Contain)
            }
        }
    }

    Component.onCompleted: menusModel.load()

    component SideButton: FlatButton {
        Layout.fillWidth: true
        orientation: Qt.Horizontal
        minWidth: 60
        navigation.panel: buttonsPanel
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        StyledTextLabel {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap
            text: qsTrc("preferences", "Every menu and toolbar. Move, rename, remove and add whatever you like; any command can go anywhere.")
        }

        SearchField {
            Layout.fillWidth: true
            navigation.panel: NavigationPanel {
                name: "MenusTop"
                section: root.navigationSection
                order: root.navigationOrderStart + 1
            }
            onSearchTextChanged: menusModel.searchText = searchText
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 12

            PreferencesListFrame {
                Layout.fillWidth: true
                Layout.fillHeight: true

                StyledListView {
                    id: view
                    anchors.fill: parent
                    anchors.margins: 2
                    model: menusModel

                    navigation.section: root.navigationSection
                    navigation.order: root.navigationOrderStart + 2

                    delegate: ListItemBlank {
                        id: row

                        required property int index
                        required property string titleRole
                        required property int levelRole
                        required property bool isMenuRole
                        required property bool isSeparatorRole
                        required property bool isExpandedRole
                        required property bool isModifiedRole
                        required property bool isArchivedRole
                        required property string shortcutRole
                        required property string idRole

                        height: isSeparatorRole ? 14 : 26
                        isSelected: menusModel.currentRow === index
                        hint: idRole

                        navigation.panel: view.navigation
                        navigation.row: index
                        navigation.accessible.name: isSeparatorRole ? qsTrc("preferences", "Separator") : titleRole
                        navigation.onActiveChanged: {
                            if (navigation.active) {
                                menusModel.currentRow = index
                            }
                        }

                        onClicked: menusModel.currentRow = index
                        onDoubleClicked: menusModel.toggleExpanded(index)

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 6 + row.levelRole * 20
                            anchors.rightMargin: 14
                            spacing: 6

                            FlatButton {
                                Layout.preferredWidth: 16
                                Layout.preferredHeight: 16
                                margins: 0
                                minWidth: 16
                                visible: row.isMenuRole
                                opacity: 1
                                icon: row.isExpandedRole ? IconCode.MINUS : IconCode.PLUS
                                iconFont: Qt.font({ family: ui.theme.iconsFont.family, pixelSize: 11 })
                                navigation.panel: view.navigation
                                navigation.row: row.index
                                navigation.column: 1
                                onClicked: menusModel.toggleExpanded(row.index)
                            }

                            Item {
                                Layout.preferredWidth: 16
                                visible: !row.isMenuRole && !row.isSeparatorRole
                            }

                            Rectangle {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 1
                                color: ui.theme.strokeColor
                                visible: row.isSeparatorRole
                            }

                            StyledTextLabel {
                                Layout.fillWidth: true
                                visible: !row.isSeparatorRole
                                horizontalAlignment: Text.AlignLeft
                                font: row.levelRole === 0 ? ui.theme.bodyBoldFont : ui.theme.bodyFont
                                opacity: row.isArchivedRole ? 0.45 : 1
                                text: row.titleRole + (row.isModifiedRole ? " *" : "")
                                      + (row.isArchivedRole ? "  (" + qsTrc("preferences", "archived") + ")" : "")
                            }

                            StyledTextLabel {
                                visible: Boolean(row.shortcutRole)
                                opacity: 0.6
                                text: row.shortcutRole
                            }
                        }
                    }
                }
            }

            ColumnLayout {
                Layout.preferredWidth: 190
                Layout.maximumWidth: 190
                Layout.fillHeight: true
                spacing: 6

                NavigationPanel {
                    id: buttonsPanel
                    name: "MenusButtons"
                    section: root.navigationSection
                    order: root.navigationOrderStart + 3
                    direction: NavigationPanel.Vertical
                }

                StyledTextLabel {
                    text: qsTrc("preferences", "Name")
                }

                PreferencesValueField {
                    id: nameField
                    Layout.fillWidth: true
                    implicitHeight: 28
                    enabled: menusModel.canRename
                    navigation.panel: buttonsPanel
                    navigation.order: 1
                    value: menusModel.currentTitle
                    hint: qsTrc("preferences", "Original name")
                    onEntered: function (text) {
                        menusModel.rename(text)
                    }
                }

                RowLayout {
                    Layout.topMargin: 6
                    spacing: 6

                    SideButton {
                        navigation.order: 2
                        icon: IconCode.ARROW_UP
                        toolTipTitle: qsTrc("preferences", "Move up")
                        enabled: menusModel.canMoveUp
                        onClicked: menusModel.moveUp()
                    }
                    SideButton {
                        navigation.order: 3
                        icon: IconCode.ARROW_DOWN
                        toolTipTitle: qsTrc("preferences", "Move down")
                        enabled: menusModel.canMoveDown
                        onClicked: menusModel.moveDown()
                    }
                }

                RowLayout {
                    spacing: 6

                    SideButton {
                        navigation.order: 4
                        icon: IconCode.ARROW_LEFT
                        toolTipTitle: qsTrc("preferences", "Move out of this submenu")
                        enabled: menusModel.canMoveOut
                        onClicked: menusModel.moveOut()
                    }
                    SideButton {
                        navigation.order: 5
                        icon: IconCode.ARROW_RIGHT
                        toolTipTitle: qsTrc("preferences", "Move into the submenu above")
                        enabled: menusModel.canMoveIn
                        onClicked: menusModel.moveIn()
                    }
                }

                SideButton {
                    id: addCommandButton
                    Layout.topMargin: 6
                    navigation.order: 6
                    text: qsTrc("preferences", "Add command…")
                    enabled: menusModel.canAdd
                    onClicked: commandPicker.toggleOpened()

                    CommandPickerPopup {
                        id: commandPicker
                        parent: addCommandButton
                        onPicked: function (command) {
                            menusModel.addCommand(command)
                        }
                    }
                }

                SideButton {
                    navigation.order: 7
                    text: qsTrc("preferences", "Add submenu")
                    enabled: menusModel.canAddMenu
                    onClicked: menusModel.addMenu(qsTrc("preferences", "New menu"))
                }

                SideButton {
                    navigation.order: 8
                    text: qsTrc("preferences", "Add separator")
                    enabled: menusModel.canAdd
                    onClicked: menusModel.addSeparator()
                }

                SideButton {
                    Layout.topMargin: 6
                    navigation.order: 9
                    text: qsTrc("preferences", "Remove")
                    enabled: menusModel.canEdit
                    onClicked: menusModel.remove()
                }

                Item {
                    Layout.fillHeight: true
                }

                SideButton {
                    navigation.order: 10
                    text: qsTrc("preferences", "Reset this menu")
                    enabled: menusModel.canReset
                    onClicked: menusModel.resetCurrentMenu()
                }

                SideButton {
                    navigation.order: 11
                    text: qsTrc("preferences", "Reset all menus")
                    enabled: menusModel.isAnyModified
                    onClicked: menusModel.resetAll()
                }
            }
        }
    }
}

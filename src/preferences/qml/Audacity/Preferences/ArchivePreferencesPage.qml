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

    ArchivePreferencesModel {
        id: archiveModel
    }

    Component.onCompleted: archiveModel.load()

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        StyledTextLabel {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap
            text: qsTrc("preferences", "What is checked goes into the archive and disappears from the menus, toolbars and windows. Nothing is deleted: shortcuts still work, and the archive can be opened at any time.")
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            NavigationPanel {
                id: topPanel
                name: "ArchiveTop"
                section: root.navigationSection
                order: root.navigationOrderStart + 1
                direction: NavigationPanel.Horizontal
            }

            CheckBox {
                navigation.panel: topPanel
                navigation.order: 1
                text: qsTrc("preferences", "Show archived items for now")
                checked: archiveModel.isArchiveOpen
                onClicked: archiveModel.isArchiveOpen = !checked
            }

            Item {
                Layout.fillWidth: true
            }

            FlatButton {
                navigation.panel: topPanel
                navigation.order: 2
                text: qsTrc("preferences", "Archive by clicking…")
                toolTipTitle: qsTrc("preferences", "Closes the settings. Then click the menu items and buttons you don't want")
                onClicked: {
                    archiveModel.startPicking()
                    root.applyRequested(true)
                }
            }

            FlatButton {
                navigation.panel: topPanel
                navigation.order: 3
                text: qsTrc("preferences", "Empty the archive")
                enabled: archiveModel.archivedCount > 0
                onClicked: archiveModel.emptyArchive()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12

            SearchField {
                Layout.fillWidth: true
                navigation.panel: topPanel
                navigation.order: 4
                onSearchTextChanged: archiveModel.searchText = searchText
            }

            CheckBox {
                navigation.panel: topPanel
                navigation.order: 5
                text: qsTrc("preferences", "Only archived")
                checked: archiveModel.onlyArchived
                onClicked: archiveModel.onlyArchived = !checked
            }
        }

        PreferencesListFrame {
            Layout.fillWidth: true
            Layout.fillHeight: true

            StyledListView {
                id: view
                anchors.fill: parent
                anchors.margins: 2
                model: archiveModel

                navigation.section: root.navigationSection
                navigation.order: root.navigationOrderStart + 2

                delegate: Item {
                    id: row

                    required property int index
                    required property string titleRole
                    required property string descriptionRole
                    required property bool isSectionRole
                    required property bool isArchivedRole
                    required property bool isPartlyArchivedRole

                    width: view.width
                    height: isSectionRole ? 32 : Boolean(descriptionRole) ? 42 : 26

                    PreferencesSectionBar {
                        anchors.fill: parent
                        visible: row.isSectionRole
                        text: row.titleRole
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 16
                        spacing: 10
                        visible: !row.isSectionRole

                        CheckBox {
                            checked: row.isArchivedRole
                            isIndeterminate: row.isPartlyArchivedRole
                            navigation.panel: view.navigation
                            navigation.row: row.index
                            onClicked: archiveModel.toggle(row.index)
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
                                visible: Boolean(row.descriptionRole)
                                horizontalAlignment: Text.AlignLeft
                                opacity: 0.6
                                text: row.descriptionRole
                            }
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        anchors.leftMargin: 34
                        visible: !row.isSectionRole
                        onClicked: archiveModel.toggle(row.index)
                    }
                }
            }
        }
    }
}

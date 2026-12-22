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

    ColorsPreferencesModel {
        id: colorsModel
    }

    Component.onCompleted: colorsModel.load()

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        StyledTextLabel {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignLeft
            wrapMode: Text.WordWrap
            text: qsTrc("preferences", "Every colour of the current theme. Changes show at once; Cancel takes them back.")
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            NavigationPanel {
                id: topPanel
                name: "ColorsTop"
                section: root.navigationSection
                order: root.navigationOrderStart + 1
                direction: NavigationPanel.Horizontal
            }

            SearchField {
                Layout.fillWidth: true
                navigation.panel: topPanel
                navigation.order: 1
                onSearchTextChanged: colorsModel.searchText = searchText
            }

            CheckBox {
                navigation.panel: topPanel
                navigation.order: 2
                text: qsTrc("preferences", "Only changed")
                checked: colorsModel.onlyModified
                onClicked: colorsModel.onlyModified = !checked
            }

            FlatButton {
                navigation.panel: topPanel
                navigation.order: 3
                text: qsTrc("preferences", "Import…")
                minWidth: 80
                onClicked: colorsModel.importFromFile()
            }

            FlatButton {
                navigation.panel: topPanel
                navigation.order: 4
                text: qsTrc("preferences", "Export…")
                minWidth: 80
                onClicked: colorsModel.exportToFile()
            }

            FlatButton {
                navigation.panel: topPanel
                navigation.order: 5
                text: qsTrc("preferences", "Reset all")
                minWidth: 80
                enabled: colorsModel.isAnyModified
                onClicked: colorsModel.resetAll()
            }
        }

        PreferencesListFrame {
            Layout.fillWidth: true
            Layout.fillHeight: true

            StyledListView {
                id: view
                anchors.fill: parent
                anchors.margins: 2

                model: colorsModel
                reuseItems: false

                navigation.section: root.navigationSection
                navigation.order: root.navigationOrderStart + 2

                delegate: Item {
                    id: row

                    required property int index
                    required property string keyRole
                    required property string titleRole
                    required property bool isSectionRole
                    required property bool isColorRole
                    required property color colorRole
                    required property string textRole
                    required property bool isModifiedRole

                    width: view.width
                    height: isSectionRole ? 32 : 30

                    PreferencesSectionBar {
                        anchors.fill: parent
                        visible: row.isSectionRole
                        text: row.titleRole
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 16
                        spacing: 8
                        visible: !row.isSectionRole

                        ColorPicker {
                            Layout.preferredWidth: 44
                            Layout.preferredHeight: 22
                            visible: row.isColorRole
                            allowAlpha: true
                            color: row.colorRole
                            navigation.panel: view.navigation
                            navigation.row: row.index
                            navigation.column: 1
                            onNewColorSelected: function (newColor) {
                                //! NOTE Qt writes transparent colours as #AARRGGBB, the themes as #RRGGBBAA
                                const text = newColor.toString()
                                colorsModel.setValue(row.keyRole, text.length === 9 ? "#" + text.slice(3) + text.slice(1, 3) : text)
                            }
                        }

                        Item {
                            Layout.preferredWidth: 44
                            visible: !row.isColorRole
                        }

                        StyledTextLabel {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignLeft
                            text: row.titleRole
                            font: row.isModifiedRole ? ui.theme.bodyBoldFont : ui.theme.bodyFont
                        }

                        StyledTextLabel {
                            Layout.preferredWidth: 250
                            horizontalAlignment: Text.AlignLeft
                            opacity: 0.6
                            text: row.keyRole
                        }

                        PreferencesValueField {
                            Layout.preferredWidth: 110
                            navigation.panel: view.navigation
                            navigation.row: row.index
                            navigation.column: 2
                            value: row.textRole
                            onEntered: function (text) {
                                if (!colorsModel.setValue(row.keyRole, text)) {
                                    restore()
                                }
                            }
                        }

                        FlatButton {
                            Layout.preferredWidth: 26
                            Layout.preferredHeight: 24
                            navigation.panel: view.navigation
                            navigation.row: row.index
                            navigation.column: 3
                            icon: IconCode.UNDO
                            toolTipTitle: qsTrc("preferences", "Original value")
                            enabled: row.isModifiedRole
                            onClicked: colorsModel.resetValue(row.keyRole)
                        }
                    }
                }
            }
        }
    }
}

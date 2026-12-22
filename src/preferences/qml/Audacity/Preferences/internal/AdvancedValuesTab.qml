/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
import QtQuick
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents

import Audacity.Preferences

//! Every value the program keeps, by its real name
ColumnLayout {
    id: root

    property NavigationSection navigationSection: null
    property int navigationOrderStart: 0

    spacing: 12

    function load() {
        valuesModel.load()
    }

    AdvancedPreferencesModel {
        id: valuesModel
    }

    NavigationPanel {
        id: topPanel
        name: "AdvancedValuesTop"
        section: root.navigationSection
        order: root.navigationOrderStart
        enabled: root.visible
        direction: NavigationPanel.Horizontal
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 12

        SearchField {
            id: searchField
            Layout.fillWidth: true
            navigation.panel: topPanel
            navigation.order: 1
            onSearchTextChanged: valuesModel.searchText = searchText
        }

        CheckBox {
            navigation.panel: topPanel
            navigation.order: 2
            text: qsTrc("preferences", "Only changed")
            checked: valuesModel.onlyModified
            onClicked: valuesModel.onlyModified = !checked
        }
    }

    PreferencesListFrame {
        Layout.fillWidth: true
        Layout.fillHeight: true

        StyledListView {
            id: view
            anchors.fill: parent
            anchors.margins: 2
            model: valuesModel

            navigation.section: root.navigationSection
            navigation.order: root.navigationOrderStart + 1
            navigation.enabled: root.visible

            delegate: Item {
                id: row

                required property int index
                required property string keyRole
                required property string descriptionRole
                required property string typeRole
                required property string valueRole
                required property string defaultRole
                required property bool isBoolRole
                required property bool isModifiedRole
                required property bool isMissingRole

                width: view.width
                height: Boolean(descriptionRole) ? 42 : 30

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 16
                    spacing: 8

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0

                        StyledTextLabel {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignLeft
                            font: row.isModifiedRole ? ui.theme.bodyBoldFont : ui.theme.bodyFont
                            opacity: row.isMissingRole ? 0.6 : 1
                            text: row.keyRole
                        }

                        StyledTextLabel {
                            Layout.fillWidth: true
                            visible: Boolean(row.descriptionRole)
                            horizontalAlignment: Text.AlignLeft
                            opacity: 0.6
                            text: row.descriptionRole
                        }
                    }

                    StyledTextLabel {
                        Layout.preferredWidth: 48
                        opacity: 0.6
                        text: row.typeRole
                    }

                    Item {
                        Layout.preferredWidth: 260
                        Layout.fillHeight: true

                        CheckBox {
                            anchors.verticalCenter: parent.verticalCenter
                            visible: row.isBoolRole
                            checked: row.valueRole === "true" || row.valueRole === "1"
                            text: checked ? "true" : "false"
                            navigation.panel: view.navigation
                            navigation.row: row.index
                            navigation.column: 1
                            onClicked: valuesModel.setValue(row.index, checked ? "false" : "true")
                        }

                        PreferencesValueField {
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            visible: !row.isBoolRole
                            value: row.valueRole
                            hint: row.isMissingRole ? qsTrc("preferences", "not set: built-in value") : ""
                            navigation.panel: view.navigation
                            navigation.row: row.index
                            navigation.column: 2
                            onEntered: function (text) {
                                if (!valuesModel.setValue(row.index, text)) {
                                    restore()
                                }
                            }
                        }
                    }

                    FlatButton {
                        Layout.preferredWidth: 26
                        Layout.preferredHeight: 24
                        icon: IconCode.UNDO
                        enabled: row.isModifiedRole
                        toolTipTitle: qsTrc("preferences", "Original value")
                        toolTipDescription: row.defaultRole
                        navigation.panel: view.navigation
                        navigation.row: row.index
                        navigation.column: 3
                        onClicked: valuesModel.resetValue(row.index)
                    }
                }
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        NavigationPanel {
            id: addPanel
            name: "AdvancedValuesAdd"
            section: root.navigationSection
            order: root.navigationOrderStart + 2
            enabled: root.visible
            direction: NavigationPanel.Horizontal
        }

        StyledTextLabel {
            text: qsTrc("preferences", "Another value")
        }

        PreferencesValueField {
            id: newKey
            Layout.fillWidth: true
            implicitHeight: 28
            hint: qsTrc("preferences", "Name")
            navigation.panel: addPanel
            navigation.order: 1
        }

        PreferencesValueField {
            id: newValue
            Layout.preferredWidth: 200
            implicitHeight: 28
            hint: qsTrc("preferences", "Value")
            navigation.panel: addPanel
            navigation.order: 2
        }

        FlatButton {
            text: qsTrc("preferences", "Set")
            minWidth: 60
            navigation.panel: addPanel
            navigation.order: 3
            onClicked: {
                const key = newKey.inputField.text
                if (!valuesModel.addValue(key, newValue.inputField.text)) {
                    return
                }

                //! NOTE Show where it went
                if (valuesModel.rowOf(key) < 0) {
                    searchField.clear()
                }
                view.positionViewAtIndex(valuesModel.rowOf(key), ListView.Center)

                newKey.clear()
                newValue.clear()
            }
        }
    }

    StyledTextLabel {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignLeft
        opacity: 0.6
        text: valuesModel.filePath
    }
}

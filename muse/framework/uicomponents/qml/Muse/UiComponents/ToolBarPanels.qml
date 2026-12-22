/*
 * SPDX-License-Identifier: GPL-3.0-only
 * mixo: a toolbar laid out as the overlay of a drafting tablet
 *
 * The separators divide the items into groups, and every group is a panel of keys that touch each other.
 * Whatever is no button (a display, a meter) gets a cell of its own, with its caption at the bottom.
 */
import QtQuick

import Muse.Ui
import Muse.UiComponents

Item {
    id: root

    property var model: null

    //! Large keys with captions, or small ones with only a pictogram
    property bool captions: true

    property int maximumWidth: -1
    property int spacing: 5
    readonly property int keyHeight: captions ? 2 * ui.theme.toolbarIconsFont.pixelSize + 18 : 28

    //! type of an item => Component, which gets the item as `itemData`
    property var componentCallback: null
    //! items of a group => title of its panel
    property var titleCallback: null
    //! item => caption
    property var captionCallback: null

    property NavigationPanel navigationPanel: NavigationPanel {
        name: root.objectName !== "" ? root.objectName : "ToolBarPanels"
        enabled: root.enabled && root.visible

        accessible.name: "ToolBar"
        accessible.visualItem: root
    }

    readonly property var groups: {
        let result = []
        let group = []
        const items = root.model?.items ?? []

        for (let i = 0; i < items.length; ++i) {
            if (items[i]?.type === ToolBarItemType.SEPARATOR) {
                if (group.length > 0) {
                    result.push(group)
                }
                group = []
            } else if (items[i]) {
                group.push({ "item": items[i], "index": i })
            }
        }
        if (group.length > 0) {
            result.push(group)
        }
        return result
    }

    width: panels.width
    height: panels.height

    Component.onCompleted: {
        root.model?.load()
    }

    Flow {
        id: panels

        width: {
            let result = 0
            for (let i = 0; i < children.length; ++i) {
                if (children[i].width > 0) {
                    result += children[i].width + spacing
                }
            }
            result = Math.max(0, result - spacing)
            return root.maximumWidth > 0 ? Math.min(result, root.maximumWidth) : result
        }

        spacing: root.spacing

        Repeater {
            model: root.groups

            Panel {
                id: panel

                required property var modelData

                title: root.captions && root.titleCallback ? root.titleCallback(modelData.map(entry => entry.item)) : ""

                width: cells.width + 2 * contentMargin
                height: contentTop + cells.height + contentMargin

                //! Small keys and fields stand on one white field
                Cell {
                    x: cells.x
                    y: cells.y
                    width: cells.width
                    height: cells.height
                    visible: !root.captions
                }

                Flow {
                    id: cells

                    x: panel.contentMargin
                    y: panel.contentTop

                    width: {
                        let result = 1
                        for (let i = 0; i < children.length; ++i) {
                            if (children[i].width > 0) {
                                result += children[i].width - 1
                            }
                        }
                        return root.maximumWidth > 0 ? Math.min(result, root.maximumWidth - 2 * panel.contentMargin) : result
                    }

                    spacing: -1

                    Repeater {
                        model: panel.modelData

                        Item {
                            id: cell

                            required property var modelData

                            readonly property var itemData: modelData.item
                            readonly property string caption: root.captions && root.captionCallback && itemData ? root.captionCallback(itemData) : ""
                            readonly property FlatButton key: loader.item as FlatButton

                            width: key ? key.width : Math.max(loader.width, captionLabel.implicitWidth) + 12
                            height: root.keyHeight

                            Cell {
                                anchors.fill: parent
                                visible: root.captions && !cell.key
                            }

                            Loader {
                                id: loader

                                x: cell.key ? 0 : Math.round((cell.width - width) / 2)
                                y: cell.key ? 0 : Math.round((cell.height - height - (captionLabel.visible ? captionLabel.height : 0)) / 2)

                                sourceComponent: cell.itemData ? (root.componentCallback ? root.componentCallback(cell.itemData.type) : null) ?? keyComponent
                                                               : null

                                onLoaded: {
                                    item.itemData = cell.itemData

                                    if (item.navigation) {
                                        item.navigation.panel = root.navigationPanel
                                        item.navigation.row = -1
                                        item.navigation.column = cell.modelData.index * 100
                                    }

                                    if (cell.key) {
                                        cell.key.isKey = Qt.binding(() => root.captions)
                                        cell.key.caption = Qt.binding(() => cell.caption)
                                        cell.key.margins = 4
                                        cell.key.minWidth = 0
                                        cell.key.width = Qt.binding(() => Math.max(root.keyHeight, Math.min(cell.key.implicitWidth, 2 * root.keyHeight)))
                                        cell.key.height = Qt.binding(() => root.keyHeight)
                                    }
                                }
                            }

                            StyledTextLabel {
                                id: captionLabel

                                anchors.horizontalCenter: parent.horizontalCenter
                                anchors.bottom: parent.bottom
                                anchors.bottomMargin: 3

                                visible: !cell.key && !isEmpty
                                text: cell.caption
                                font.pixelSize: Math.max(9, ui.theme.bodyFont.pixelSize - 3)
                                font.capitalization: Font.AllUppercase
                                font.letterSpacing: 0.5
                            }
                        }
                    }
                }
            }
        }
    }

    Component {
        id: keyComponent

        StyledToolBarItem {}
    }
}

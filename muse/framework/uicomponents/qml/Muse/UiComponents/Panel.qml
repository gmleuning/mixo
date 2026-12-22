/*
 * SPDX-License-Identifier: GPL-3.0-only
 * mixo: a group of cells, with a thick frame around them and its title on a tab on top of the frame
 */
import QtQuick

import Muse.Ui
import Muse.UiComponents

Item {
    id: root

    property alias title: label.text
    property alias color: frame.color

    readonly property int frameWidth: 3
    readonly property int tabHeight: tab.visible ? tab.height : 0

    //! The room for the cells
    readonly property int contentTop: frame.y + frameWidth
    readonly property int contentMargin: frameWidth

    Rectangle {
        id: frame

        y: tab.visible ? tab.height - root.frameWidth : 0
        width: root.width
        height: root.height - y

        color: "transparent"
        border.width: root.frameWidth
        border.color: ui.theme.extra["panel_frame_color"] ?? ui.theme.strokeColor
    }

    Rectangle {
        id: tab

        visible: !label.isEmpty

        anchors.horizontalCenter: parent.horizontalCenter
        width: Math.min(Math.ceil(label.implicitWidth) + 16, root.width)
        height: Math.max(15, Math.ceil(label.implicitHeight) + 2)

        color: ui.theme.accentColor

        StyledTextLabel {
            id: label

            anchors.fill: parent
            anchors.leftMargin: 4
            anchors.rightMargin: 4

            color: ui.theme.extra["accent_text_color"] ?? ui.theme.fontSecondaryColor
            font.family: ui.theme.bodyBoldFont.family
            font.pixelSize: Math.max(9, ui.theme.bodyFont.pixelSize - 2)
            font.bold: true
            font.capitalization: Font.AllUppercase
            font.letterSpacing: 0.5
        }
    }
}

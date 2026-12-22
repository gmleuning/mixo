/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
import QtQuick
import QtQuick.Controls

import Muse.Ui
import Muse.UiComponents

RadioDelegate {
    id: root

    property Component iconComponent: null
    property string title: ""
    property bool iconOnly: false

    property int orientation: Qt.Vertical
    readonly property bool isVertical: orientation === Qt.Vertical

    property font normalStateFont: ui.theme.largeBodyFont
    property font selectedStateFont: ui.theme.largeBodyBoldFont

    property alias navigation: navCtrl

    property bool capitals: false
    readonly property string shownTitle: capitals ? title.toLocaleUpperCase() : title

    //! The color for icons and texts on the tab
    readonly property color contentColor: backgroundRect.contentColor
    readonly property color contentAccentColor: checked || hovered ? contentColor : ui.theme.extra["icon_accent_color"]

    height: isVertical ? 36 : 44

    spacing: 30
    leftPadding: 0
    rightPadding: 0

    onToggled: {
        navigation.requestActiveByInteraction()
    }

    NavigationControl {
        id: navCtrl
        name: root.objectName
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.RadioButton
        accessible.name: root.title
        accessible.checked: root.checked

        onActiveChanged: {
            if (navCtrl.active) {
                root.forceActiveFocus()
            }
        }

        onTriggered: root.toggled()
    }

    background: Cell {
        id: backgroundRect
        anchors.fill: parent

        checked: root.checked
        highlighted: root.hovered

        NavigationFocusBorder { navigationCtrl: navCtrl; drawOutsideParent: false }
    }

    contentItem: Item {
        anchors.fill: parent
        anchors.leftMargin: root.leftPadding
        anchors.rightMargin: root.rightPadding

        implicitWidth: root.leftPadding + contentRow.implicitWidth + root.rightPadding
        implicitHeight: contentRow.implicitHeight

        TextMetrics {
            id: textMetricsNormal
            font: root.normalStateFont
            text: root.shownTitle
        }

        TextMetrics {
            id: textMetricsSelected
            font: root.selectedStateFont
            text: root.shownTitle
        }

        Row {
            id: contentRow
            anchors.fill: parent
            spacing: root.spacing

            Loader {
                anchors.verticalCenter: parent.verticalCenter
                sourceComponent: root.iconComponent
                visible: Boolean(root.iconComponent)
            }

            StyledTextLabel {
                id: textLabel
                anchors.verticalCenter: parent.verticalCenter

                horizontalAlignment: root.isVertical ? Text.AlignHCenter : Text.AlignLeft
                font: root.normalStateFont
                text: root.shownTitle
                color: root.contentColor
                width: Math.max(textMetricsNormal.advanceWidth, textMetricsSelected.advanceWidth)

                visible: !root.iconOnly
            }
        }
    }

    indicator: Item {}

    states: [
        State {
            name: "SELECTED"
            when: root.checked

            PropertyChanges {
                target: textLabel
                font: root.selectedStateFont
            }
        }
    ]
}

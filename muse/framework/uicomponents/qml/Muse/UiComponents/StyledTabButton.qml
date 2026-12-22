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

TabButton {
    id: root

    property bool fillWidth: false

    readonly property TabBar tabBar: TabBar.tabBar
    property bool isCurrent: tabBar && (tabBar.currentItem === this)

    property alias navigation: navCtrl

    signal navigationTriggered()

    onNavigationTriggered: {
        if (tabBar) {
            tabBar.currentIndex = TabBar.index
        }
    }

    width: fillWidth && tabBar
           ? (tabBar.width - (tabBar.count - 1) * tabBar.spacing) / tabBar.count
           : implicitWidth

    leftPadding: 14
    rightPadding: 14

    font.family: ui.theme.bodyFont.family
    font.pixelSize: ui.theme.bodyFont.pixelSize
    font.capitalization: Font.AllUppercase
    font.letterSpacing: 0.5

    onPressed: {
        navigation.requestActiveByInteraction()

        root.ensureActiveFocus()
    }

    function ensureActiveFocus() {
        if (!root.activeFocus) {
            root.forceActiveFocus()
        }
    }

    NavigationControl {
        id: navCtrl
        name: root.objectName != "" ? root.objectName : "TabButton"
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.RadioButton
        accessible.name: root.text
        accessible.checked: root.isCurrent

        onActiveChanged: function(active) {
            if (active) {
                root.ensureActiveFocus()
            }
        }
        onTriggered: root.navigationTriggered()
    }

    contentItem: StyledTextLabel {
        id: textLabel
        text: root.text
        font: root.font
        color: cell.contentColor
        displayTruncatedTextOnHover: true
    }

    background: Item {
        implicitHeight: 32

        Cell {
            id: cell
            anchors.fill: parent
            checked: root.isCurrent
            highlighted: root.hovered

            NavigationFocusBorder { navigationCtrl: navCtrl; drawOutsideParent: false }
        }
    }
}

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
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

import Muse.Ui
import Muse.UiComponents

RadioDelegate {
    id: root

    //! NOTE Don't use the `icon` property.
    //!      It's a property of the ancestor of RadioDelegate
    //!      and has the wrong type (QQuickIcon).
    //!      It can't be overridden either, as it is marked `FINAL`.
    property int iconCode: IconCode.NONE
    property int iconFontSize: ui.theme.iconsFont.pixelSize

    property string toolTipTitle: ""
    property string toolTipDescription: ""
    property string toolTipShortcut: ""

    property bool transparent: false

    property alias navigation: navCtrl
    property alias navigationFocusBorder: navigationFocusBorder

    ButtonGroup.group: ListView.view && ListView.view instanceof RadioButtonGroup ? ListView.view.radioButtonGroup : null

    implicitHeight: {
        if (ListView.view && ListView.view.orientation === ListView.Horizontal) {
            return ListView.view.height
        } else {
            return ui.theme.defaultButtonSize
        }
    }
    implicitWidth: {
        if (ListView.view) {
            if (ListView.view.orientation === ListView.Horizontal) {
                return (ListView.view.width - (ListView.view.spacing * (ListView.view.count - 1))) / ListView.view.count
            } else {
                return ListView.view.width
            }
        } else {
            return ui.theme.defaultButtonSize
        }
    }

    hoverEnabled: root.enabled

    onClicked: {
        navigation.requestActiveByInteraction()
    }

    onPressedChanged: {
        ui.tooltip.hide(root, true)
    }

    onHoveredChanged: {
        if (!Boolean(root.toolTipTitle)) {
            return
        }

        if (hovered) {
            ui.tooltip.show(root, root.toolTipTitle, root.toolTipDescription, root.toolTipShortcut)
        } else {
            ui.tooltip.hide(root)
        }
    }

    NavigationControl {
        id: navCtrl
        name: root.objectName != "" ? root.objectName : "FlatRadioButton"
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.RadioButton
        accessible.name: root.text
        accessible.checked: root.checked

        onTriggered: root.toggled()
    }

    background: Cell {
        id: backgroundRect

        anchors.fill: parent

        NavigationFocusBorder {
            id: navigationFocusBorder
            navigationCtrl: navCtrl
        }

        transparent: root.transparent
        checked: root.checked
        highlighted: root.hovered || root.pressed
    }

    contentItem: Loader {
        id: contentLoader

        sourceComponent: {
            if (root.iconCode && root.iconCode !== IconCode.NONE) {
                return iconComponent
            }

            if (root.text) {
                return textComponent
            }

            return null
        }

        Component {
            id: iconComponent

            StyledIconLabel {
                iconCode: root.iconCode
                font.pixelSize: root.iconFontSize
                color: backgroundRect.contentColor
                accentColor: root.checked || root.hovered ? color : ui.theme.extra["icon_accent_color"]
            }
        }

        Component {
            id: textComponent

            StyledTextLabel {
                text: root.text
                color: backgroundRect.contentColor
                maximumLineCount: 1
            }
        }
    }

    indicator: null
}

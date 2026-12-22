/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore BVBA and others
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

import Muse.Ui
import Muse.UiComponents

Bevel {
    id: root

    property bool highlight: false
    property var mouseArea: null
    property bool down: false

    //! Not used: buttons are square. The users of this item still set it
    property real radius: 0

    shape: {
        if (down || (mouseArea && mouseArea.pressed)) {
            return BevelRectangle.Sunken
        }
        return mouseArea && mouseArea.containsMouse ? BevelRectangle.Raised : BevelRectangle.Flat
    }

    color: mouseArea && mouseArea.containsMouse ? (ui.theme.extra["button_hover_color"] ?? ui.theme.buttonColor) : "transparent"

    Rectangle {
        id: focusBorder
        anchors.fill: parent
        visible: root.highlight
        color: "transparent"
        border.color: ui.theme.fontPrimaryColor
        border.width: ui.theme.navCtrlBorderWidth
    }
}

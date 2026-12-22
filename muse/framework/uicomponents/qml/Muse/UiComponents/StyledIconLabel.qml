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
import Muse.Ui

StyledTextLabel {
    id: root

    property int iconCode: IconCode.NONE
    readonly property bool isEmpty: iconCode === IconCode.NONE

    //! The icons are drawn in three layers: the ink (`color`), what the lines enclose, and the accent
    readonly property bool layered: font.family === "MixoIcon"
    property color fillColor: ui.theme.extra["icon_fill_color"] ?? "transparent"
    property color accentColor: ui.theme.extra["icon_accent_color"] ?? color

    font {
        family: ui.theme.iconsFont.family
        pixelSize: ui.theme.iconsFont.pixelSize
    }

    component Layer: Text {
        anchors.fill: parent
        text: root.text
        visible: root.layered && !root.isEmpty
        font.pixelSize: root.font.pixelSize
        horizontalAlignment: root.horizontalAlignment
        verticalAlignment: root.verticalAlignment
    }

    Layer {
        z: -1
        font.family: "MixoIcon Fill"
        color: root.fillColor
    }

    Layer {
        font.family: "MixoIcon Accent"
        color: root.accentColor
    }

    text: !isEmpty ? String.fromCharCode(iconCode) : ""
}

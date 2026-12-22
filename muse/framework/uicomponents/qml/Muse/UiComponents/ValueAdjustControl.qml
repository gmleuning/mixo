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
import Muse.UiComponents

Column {
    id: root

    readonly property bool containsMouse: increaseMouseArea.containsMouse || decreaseMouseArea.containsMouse

    property alias canIncrease: increaseButton.enabled
    property alias canDecrease: decreaseButton.enabled

    signal increaseButtonClicked
    signal decreaseButtonClicked

    width: 18
    height: parent.height


    Bevel {
        id: increaseButton
        width: parent.width
        height: parent.height / 2

        shape: increaseMouseArea.pressed && increaseMouseArea.enabled ? BevelRectangle.Sunken : BevelRectangle.Raised
        color: increaseMouseArea.containsMouse ? (ui.theme.extra["button_hover_color"] ?? ui.theme.buttonColor) : ui.theme.buttonColor

        StyledIconLabel {
            anchors.centerIn: parent
            iconCode: IconCode.SMALL_ARROW_UP
        }

        onEnabledChanged: {
            // If the button becomes disabled, the mouse area does not emit the
            // `released` signal anymore, so we'll stop the repeat timer here.
            if (!enabled) {
                continuousIncreaseTimer.running = false
            }
        }

        MouseArea {
            id: increaseMouseArea
            anchors.fill: parent

            enabled: increaseButton.enabled
            hoverEnabled: true
            preventStealing: true

            onClicked: { root.increaseButtonClicked() }
            onPressAndHold: { continuousIncreaseTimer.running = true }
            onReleased: { continuousIncreaseTimer.running = false }

            Timer {
                id: continuousIncreaseTimer

                interval: 100
                repeat: true

                onTriggered: { root.increaseButtonClicked() }
            }
        }

    }

    Bevel {
        id: decreaseButton
        width: parent.width
        height: parent.height / 2

        shape: decreaseMouseArea.pressed && decreaseMouseArea.enabled ? BevelRectangle.Sunken : BevelRectangle.Raised
        color: decreaseMouseArea.containsMouse ? (ui.theme.extra["button_hover_color"] ?? ui.theme.buttonColor) : ui.theme.buttonColor

        StyledIconLabel {
            anchors.centerIn: parent
            iconCode: IconCode.SMALL_ARROW_DOWN
        }

        onEnabledChanged: {
            // If the button becomes disabled, the mouse area does not emit the
            // `released` signal anymore, so we'll stop the repeat timer here.
            if (!enabled) {
                continuousDecreaseTimer.running = false
            }
        }

        MouseArea {
            id: decreaseMouseArea
            anchors.fill: parent

            enabled: decreaseButton.enabled
            hoverEnabled: true
            preventStealing: true

            onClicked: { root.decreaseButtonClicked() }
            onPressAndHold: { continuousDecreaseTimer.running = true }
            onReleased: { continuousDecreaseTimer.running = false }

            Timer {
                id: continuousDecreaseTimer

                interval: 100
                repeat: true

                onTriggered: { root.decreaseButtonClicked() }
            }
        }

    }
}

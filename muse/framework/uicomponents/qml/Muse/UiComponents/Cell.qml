/*
 * SPDX-License-Identifier: GPL-3.0-only
 * mixo: the flat rectangle with a one-line outline that every button, field and frame is made of
 */
import QtQuick

import Muse.Ui
import Muse.UiComponents

Rectangle {
    id: root

    //! The mouse is on it: the cell is printed in reverse
    property bool highlighted: false

    //! It is switched on
    property bool checked: false
    property color checkedColor: ui.theme.accentColor

    //! No face and no outline, as long as nothing happens to it
    property bool transparent: false

    property color normalColor: ui.theme.buttonColor
    property color highlightColor: reverseColor
    readonly property color reverseColor: ui.theme.extra["button_hover_color"] ?? ui.theme.fontPrimaryColor

    //! The color for whatever is on the cell
    readonly property color contentColor: {
        if (checked) {
            if (Qt.colorEqual(checkedColor, ui.theme.accentColor)) {
                return ui.theme.extra["accent_text_color"] ?? ui.theme.fontSecondaryColor
            }
            return checkedColor.hslLightness > 0.5 ? ui.theme.extra["black_color"] : ui.theme.extra["white_color"]
        }
        return highlighted && Qt.colorEqual(highlightColor, reverseColor) ? (ui.theme.extra["button_hover_text_color"] ?? ui.theme.fontSecondaryColor) : ui.theme.fontPrimaryColor
    }

    color: checked ? checkedColor : (highlighted ? highlightColor : (transparent ? "transparent" : normalColor))

    border.width: transparent && !checked && !highlighted ? 0 : 1
    border.color: ui.theme.strokeColor
}

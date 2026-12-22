/*
 * SPDX-License-Identifier: GPL-3.0-only
 * mixo: BevelRectangle in the colours of the theme
 */
import QtQuick

import Muse.Ui
import Muse.UiComponents

BevelRectangle {
    color: ui.theme.buttonColor
    lightColor: ui.theme.extra["bevel_light_color"] ?? "#FFFFFF"
    shadowColor: shape === BevelRectangle.Field ? (ui.theme.extra["field_shadow_color"] ?? "#808080")
                                                : (ui.theme.extra["bevel_shadow_color"] ?? "#808080")
    darkColor: ui.theme.extra["bevel_dark_color"] ?? "#000000"
    frameColor: ui.theme.extra["bevel_dark_color"] ?? "#000000"
}

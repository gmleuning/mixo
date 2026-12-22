/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
import QtQuick

import Muse.Ui
import Muse.UiComponents

//! The title of a group of rows in a list
Rectangle {
    id: root

    property alias text: label.text

    color: ui.theme.accentColor

    StyledTextLabel {
        id: label
        anchors.fill: parent
        anchors.leftMargin: 12
        horizontalAlignment: Text.AlignLeft
        color: ui.theme.extra["accent_text_color"]
        font.family: ui.theme.bodyBoldFont.family
        font.bold: true
        font.capitalization: Font.AllUppercase
        font.letterSpacing: 0.5
    }
}

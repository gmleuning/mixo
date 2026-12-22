/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
import QtQuick

import Muse.Ui
import Muse.UiComponents

//! The title of a group of rows in a list
Bevel {
    id: root

    property alias text: label.text

    shape: BevelRectangle.Raised
    color: ui.theme.buttonColor

    StyledTextLabel {
        id: label
        anchors.fill: parent
        anchors.leftMargin: 12
        horizontalAlignment: Text.AlignLeft
        font: ui.theme.bodyBoldFont
    }
}

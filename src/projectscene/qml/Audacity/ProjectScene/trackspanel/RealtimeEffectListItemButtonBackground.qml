import QtQuick

import Muse.Ui
import Muse.UiComponents

Bevel {
    id: root

    property var mouseArea: null
    property NavigationControl navigationCtrl: null

    shape: mouseArea && mouseArea.pressed ? BevelRectangle.Sunken : BevelRectangle.Raised
    color: mouseArea && mouseArea.containsMouse ? (ui.theme.extra["button_hover_color"] ?? ui.theme.buttonColor) : ui.theme.buttonColor

    NavigationFocusBorder {
        navigationCtrl: root.navigationCtrl
    }
}

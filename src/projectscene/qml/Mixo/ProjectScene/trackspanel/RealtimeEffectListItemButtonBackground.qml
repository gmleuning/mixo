import QtQuick

import Muse.Ui
import Muse.UiComponents

Cell {
    id: root

    property var mouseArea: null
    property NavigationControl navigationCtrl: null

    highlighted: mouseArea && mouseArea.containsMouse

    NavigationFocusBorder {
        navigationCtrl: root.navigationCtrl
    }
}

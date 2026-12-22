/*
* Audacity: A Digital Audio Editor
*/
import QtQuick

import Muse.Ui 1.0
import Muse.UiComponents

FlatButton {
    id: root

    property bool isDown: true

    //! Not used: buttons are square
    property real topRightRadius: 0
    property real bottomRightRadius: 0

    icon: isDown ? IconCode.SMALL_ARROW_DOWN : IconCode.SMALL_ARROW_UP

    mouseArea.onPressAndHold: {
        continuousTimer.running = true
    }
    mouseArea.onReleased: {
        continuousTimer.running = false
    }

    Timer {
        id: continuousTimer

        interval: 100
        repeat: true

        onTriggered: {
            root.clicked(null)
        }
    }
}

/*
* Audacity: A Digital Audio Editor
*/
import QtQuick

import Muse.Ui

Item {
    id: root

    property AbstractNavigation navigationCtrl: null

    property color outerColor: ui.theme.fontPrimaryColor
    property color innerColor: ui.theme.textFieldColor

    anchors.fill: parent

    visible: navigationCtrl ? navigationCtrl.highlight : false

    Rectangle {
        anchors.fill: parent
        anchors.margins: -3

        color: "transparent"

        border.color: root.outerColor
        border.width: 2
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: -2

        color: "transparent"

        border.color: root.innerColor
        border.width: 2
    }
}

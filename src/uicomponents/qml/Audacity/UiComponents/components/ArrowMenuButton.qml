/*
* Audacity: A Digital Audio Editor
*/
import QtQuick

import Muse.Ui 1.0
import Muse.UiComponents

import "internal"

MenuButton {
    id: root

    transparent: false
    icon: IconCode.SMALL_ARROW_DOWN

    menuAnchorItem: ui.rootItem

    navigation.name: "ArrowMenuButton"
}

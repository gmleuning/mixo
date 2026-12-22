/*
* Audacity: A Digital Audio Editor
*/
import QtQuick

import Muse.Ui
import Muse.UiComponents

import Audacity.ProjectScene

TrackItem {
    id: root

    signal addLabelToSelectionRequested

    extraControlsComponent: Component {
        FlatButton {
            width: parent.width
            height: 24

            text: qsTrc("projectscene", "Add label")

            opacity: root.collapsed ? 0 : 1
            visible: opacity !== 0 && !isArchived
            Behavior on opacity {
                OpacityAnimator {
                    duration: 100
                }
            }

            readonly property bool isArchived: ui.customization.hiddenKeys.includes("command://trackedit/label-add")

            navigation.panel: root.headerNavigationPanel
            navigation.order: root.extraControlsNavigationStart
            navigation.enabled: !root.collapsed && !isArchived

            onClicked: {
                root.addLabelToSelectionRequested()
            }
        }
    }
}

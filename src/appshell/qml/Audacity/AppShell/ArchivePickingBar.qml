/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
import QtQuick
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents

//! Shown while a click on a menu item or on a button puts it into the archive instead of running it
Bevel {
    id: root

    shape: BevelRectangle.Raised
    color: ui.theme.extra["callout_warning_background_color"] ?? ui.theme.buttonColor

    implicitHeight: 44

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 8
        spacing: 12

        StyledTextLabel {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignLeft
            font: ui.theme.bodyBoldFont
            text: qsTrc("appshell", "Click a menu item or a button to put it into the archive.")
        }

        NavigationPanel {
            id: navPanel
            name: "ArchivePickingBar"
            section: NavigationSection {
                name: "ArchivePickingBar"
                order: 1000
                enabled: root.visible
            }
            order: 1
            enabled: root.visible
        }

        FlatButton {
            navigation.panel: navPanel
            navigation.order: 1
            isNarrow: true
            text: qsTrc("appshell", "Archive settings…")
            onClicked: {
                ui.customization.isPicking = false
                api.launcher.open("audacity://preferences?currentPageId=archive")
            }
        }

        FlatButton {
            navigation.panel: navPanel
            navigation.order: 2
            isNarrow: true
            accentButton: true
            text: qsTrc("appshell", "Done")
            onClicked: ui.customization.isPicking = false
        }
    }
}

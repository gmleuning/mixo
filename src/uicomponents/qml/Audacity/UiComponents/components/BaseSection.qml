/*
* Audacity: A Digital Audio Editor
*/
import QtQuick 2.15

import Muse.Ui 1.0
import Muse.UiComponents

Item {
    id: root

    default property alias contentData: sectionContent.data

    width: parent.width

    //! A section without a title belongs to the one around it
    readonly property bool isFramed: title !== ""

    implicitWidth: sectionContent.implicitWidth + 2 * sectionContent.x
    implicitHeight: sectionContent.y + sectionContent.height + (isFramed ? frame.contentMargin + padding : 0)

    property alias title: frame.title
    readonly property real availableWidth: sectionContent.width
    property int padding: 12
    property int spacing: 18
    property int columnWidth: 208
    property int columnSpacing: 12
    property int rowSpacing: 12

    property int navigationOrderStart: 0
    property int navigationOrderEnd: 0
    property NavigationPanel navigation: NavigationPanel {
        name: root.title
        direction: NavigationPanel.Vertical
        accessible.name: root.title
        enabled: root.enabled && root.visible

        onActiveChanged: function (active) {
            if (active) {
                root.forceActiveFocus()
            }
        }
    }

    Panel {
        id: frame
        anchors.fill: parent
        visible: root.isFramed
    }

    Column {
        id: sectionContent

        x: root.isFramed ? frame.contentMargin + root.padding : 0
        y: root.isFramed ? frame.contentTop + root.padding : 0
        width: root.width - 2 * x
        spacing: root.rowSpacing
    }
}

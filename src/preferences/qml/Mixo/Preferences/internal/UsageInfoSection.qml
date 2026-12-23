/*
 * mixo: A Digital Audio Editor
 */
import QtQuick 2.15

import Muse.Ui 1.0
import Muse.UiComponents

import Mixo.AppShell
import Mixo.UiComponents 1.0

BaseSection {
    id: root

    //: Heading for anonymous usage information in Preferences > General.
    title: qsTrc("appshell/preferences", "Usage info")

    property alias sendAnonymousUsageInfo: sendUsageInfoCheckBox.checked
    property string privacyPolicyUrl

    signal sendAnonymousUsageInfoChangeRequested(bool send)

    CheckBox {
        id: sendUsageInfoCheckBox
        width: parent.width

        //: This checkbox controls whether mixo sends anonymous usage information.
        text: qsTrc("appshell/preferences", "Send anonymous usage info")

        navigation.name: "SendUsageInfoCheckBox"
        navigation.panel: root.navigation
        navigation.row: 0

        onClicked: {
            root.sendAnonymousUsageInfoChangeRequested(!checked)
        }
    }

    UsageInfoDescription {
        width: parent.width
        privacyPolicyUrl: root.privacyPolicyUrl
    }
}

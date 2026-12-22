/*
* Audacity: A Digital Audio Editor
*/
import QtQuick 2.15
import QtQuick.Layouts 1.15

import Muse.Ui 1.0
import Muse.UiComponents

import Audacity.AppShell

StyledDialogView {
    id: root

    title: qsTrc("appshell/about", "About mixo")

    contentHeight: 520
    contentWidth: 640
    margins: 16

    AboutModel {
        id: aboutModel
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 16

        StyledTabBar {
            id: tabBar

            Layout.alignment: Qt.AlignLeft
            spacing: 24

            StyledTabButton {
                text: qsTrc("appshell/about", "mixo")
            }

            StyledTabButton {
                text: qsTrc("appshell/about", "Licence")
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true

            currentIndex: tabBar.currentIndex

            Bevel {
                shape: BevelRectangle.Field
                color: ui.theme.textFieldColor

                Column {
                    anchors.centerIn: parent
                    spacing: 12

                    StyledTextLabel {
                        anchors.horizontalCenter: parent.horizontalCenter

                        text: "mixo"
                        font.pixelSize: 96

                        MouseArea {
                            anchors.fill: parent

                            property int clickCount: 0

                            onClicked: {
                                clickCount++
                                if (clickCount % 3 === 0) {
                                    aboutModel.toggleDevMode()
                                }
                            }
                        }
                    }

                    StyledTextLabel {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: aboutModel.appVersion()
                    }

                    FlatButton {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: qsTrc("appshell/about", "Copy version details")
                        onClicked: {
                            aboutModel.copyRevisionToClipboard()
                        }
                    }
                }
            }

            AboutLicenceTab {
                model: aboutModel
            }
        }

        FlatButton {
            Layout.alignment: Qt.AlignRight

            //: Label of a dialog button
            text: qsTrc("global", "Close")
            isDefault: true

            onClicked: {
                root.hide()
            }
        }
    }
}

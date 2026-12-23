/*
 * Audacity: A Digital Audio Editor
 */
import QtQuick 2.15

import Muse.Ui 1.0
import Muse.UiComponents

import Audacity.UiComponents 1.0
import Audacity.Export 1.0

BaseSection {
    id: root

    title: qsTrc("preferences", "FFmpeg library")

    navigation.direction: NavigationPanel.Horizontal

    CustomFFmpegPreferencesModel {
        id: ffmpegPrefModel
    }

    Column {
        spacing: 12

        StyledTextLabel {
            text: {
                if (ffmpegPrefModel.isBuiltInFFmpegInUse) {
                    //: %1 is the version, as in "Built in, version: 7.1"
                    return qsTrc("preferences", "Built in, version: %1").arg(ffmpegPrefModel.ffmpegVersion)
                }

                //: %1 is the version, as in "Version: 7.1"
                return qsTrc("preferences", "Version: %1").arg(ffmpegPrefModel.ffmpegVersion)
            }
            visible: ffmpegPrefModel.ffmpegVersion !== ""
        }

        Row {
            spacing: 8

            TextInputField {
                id: formatField

                width: 223

                currentText: ffmpegPrefModel.ffmpegLibraryPath ?? qsTrc("preferences", "FFmpeg library not found")

                navigation.accessible.name: qsTrc("preferences", "FFmpeg library path")

                property var newLibPath

                onTextEditingFinished: function (newTextValue) {
                    let result = ffmpegPrefModel.setFFmpegLibraryPath(newTextValue)
                    currentText = ffmpegPrefModel.ffmpegLibraryPath
                    inputField.text = ffmpegPrefModel.ffmpegLibraryPath
                }
            }

            FlatButton {
                id: downloadBtn

                width: 200

                text: qsTrc("export", "Download FFmpeg")

                visible: !ffmpegPrefModel.hasBuiltInFFmpeg

                navigation.panel: root.navigation
                navigation.order: 1

                onClicked: {
                    api.launcher.openUrl("https://ffmpeg.org/download.html")
                }
            }

            FlatButton {
                id: builtInBtn

                width: 200

                text: qsTrc("preferences", "Use built-in FFmpeg")

                visible: ffmpegPrefModel.hasBuiltInFFmpeg && !ffmpegPrefModel.isBuiltInFFmpegInUse

                navigation.panel: root.navigation
                navigation.order: downloadBtn.navigation.order + 1

                onClicked: {
                    ffmpegPrefModel.useBuiltInFFmpeg()
                }
            }

            FlatButton {
                width: 248

                text: qsTrc("export", "Locate existing installation")

                navigation.panel: root.navigation
                navigation.order: builtInBtn.navigation.order + 1

                onClicked: {
                    ffmpegPrefModel.locateFFmpegLibrary()
                }
            }
        }
    }
}

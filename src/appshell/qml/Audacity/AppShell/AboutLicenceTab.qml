/*
* Audacity: A Digital Audio Editor
*/
import QtQuick 2.15

import Muse.Ui 1.0
import Muse.UiComponents

import Audacity.AppShell

// The licence asks for these notices: who wrote the program, that this is a changed version of it, and the licence
// text. This page is the one place in the program that shows them, so it has to stay.
Bevel {
    id: root

    required property AboutModel model

    shape: BevelRectangle.Field
    color: ui.theme.textFieldColor

    StyledFlickable {
        anchors.fill: parent
        anchors.margins: 12

        contentHeight: column.height

        Column {
            id: column

            width: parent.width
            spacing: 12

            component Paragraph: StyledTextLabel {
                width: column.width
                horizontalAlignment: Text.AlignLeft
                wrapMode: Text.WordWrap
                textFormat: Text.RichText
            }

            Paragraph {
                text: root.model.licenceNotice()
            }

            Repeater {
                model: root.model.creditList()

                Column {
                    required property var modelData

                    width: column.width
                    spacing: 4

                    Paragraph {
                        text: "<b>" + parent.modelData.title + "</b>"
                    }

                    Paragraph {
                        text: parent.modelData.credits.map(function (credit) {
                            if (credit.raw) {
                                return credit.raw
                            }
                            if (credit.url) {
                                return '<a href="' + credit.url + '">' + credit.name + '</a>'
                            }
                            return credit.role ? credit.name + ", " + credit.role : credit.name
                        }).join("<br>")
                    }
                }
            }

            Paragraph {
                text: root.model.gplText()
            }
        }
    }
}

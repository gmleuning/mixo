/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import Muse.Ui 
import Muse.UiComponents

/** APIDOC
 * General button
 * @class FlatButton
 * @hideconstructor
 * @example
 * import MuseApi.Controls
 *
 * ExtensionBlank {
 *      FlatButton {
 *          icon: IconCode.STAR
 *          text: "Click me"
 *          onClicked: {
 *              api.interactive.info("Test", "Clicked on button")
 *          }
 *      }
 * }
*/
FocusScope {
    id: root

    /** APIDOC
     * @member {Qml.IconCode}
     */
    property int icon: IconCode.NONE
    /** APIDOC
     * @member {String}
     */
    property string text: ""

    //!NOTE: used to sort buttons inside a button box
    property int buttonId: 0
    property int buttonRole: 0
    property bool isLeftSide: false

    property string toolTipTitle: ""
    property string toolTipDescription: ""
    property string toolTipShortcut: ""
    //!NOTE: Needed to avoid showing a tooltip when tour is shown, see tours provider
    property bool toolTipShowLocked: false

    property font iconFont: ui.theme.iconsFont
    property color iconColor: ui.theme.fontPrimaryColor
    property font textFont: ui.theme.bodyFont

    property bool transparent: false
    property bool accentButton: false

    //! A key of a toolbar: a large pictogram with a small caption below it, or only the caption
    property bool isKey: false
    property string caption: ""
    readonly property int keyHeight: 2 * ui.theme.toolbarIconsFont.pixelSize + 18

    //! An accented button that has an icon is one that is switched on, and gets the accent color.
    //! Without an icon it is the default button of a dialog, and gets a second outline.
    property bool checked: accentButton && icon !== IconCode.NONE
    property bool isDefault: accentButton && icon === IconCode.NONE && !contentItem && !isKey
    readonly property bool hovered: mouseArea.containsMouse && root.enabled

    property color normalColor: ui.theme.buttonColor
    property color hoverHitColor: ui.theme.extra["button_hover_color"] ?? ui.theme.fontPrimaryColor
    property color accentColor: ui.theme.accentColor

    //! For content items of their own, which have to change with the background
    readonly property color contentColor: (backgroundLoader.item as Cell)?.contentColor ?? ui.theme.fontPrimaryColor
    readonly property bool isContentReversed: root.checked || (root.hovered && !Qt.colorEqual(contentColor, ui.theme.fontPrimaryColor))

    property bool isNarrow: buttonType === FlatButton.Horizontal
    property real margins: isNarrow ? 12 : 16
    property real minWidth: isNarrow ? 24 : 132

    //! Not used: buttons are square. Kept because many buttons still set it
    property real backgroundRadius: 0

    property bool drawFocusBorderInsideRect: false

    property int orientation: Qt.Vertical
    readonly property bool isVertical: root.orientation === Qt.Vertical

    property alias navigation: navCtrl
    property alias accessible: navCtrl.accessible

    property alias mouseArea: mouseArea

    property bool isClickOnKeyNavTriggered: true

    property Component contentItem: null
    property Component backgroundItem: defaultBackgroundComponent

    enum ButtonType {
        TextOnly,
        IconOnly,
        Horizontal,
        Vertical,
        Custom
    }

    // Can be overridden, for buttons that have a custom content component
    // but should be sized as one of the default types
    property int buttonType: {
        if (contentItem || isKey) {
            return FlatButton.Custom
        }

        if (icon !== IconCode.NONE) {
            if (Boolean(text)) {
                return isVertical ? FlatButton.Vertical : FlatButton.Horizontal
            }

            return FlatButton.IconOnly
        }

        return FlatButton.TextOnly
    }

    /** APIDOC
     * @method
     * @signal
     */
    signal clicked(var mouse)
    // The `pressAndHold` signal is intentionally not "forwarded" here from the MouseArea for performance reasons.
    // Most buttons don't use it and Qt has optimizations if no signal is attached. If a component needs it,
    // it can hook to it directly (the mouse area is exposed via the `mouseArea` alias property).

    objectName: root.text

    implicitWidth: contentLoader.itemImplicitWidth + 2 * margins
    implicitHeight: Math.max(contentLoader.itemImplicitHeight, ui.theme.defaultButtonSize)

    function doClicked(mouse) {
        Qt.callLater(root.clicked, mouse)
    }

    NavigationControl {
        id: navCtrl
        name: root.objectName !== "" ? root.objectName : "FlatButton"
        enabled: root.enabled && root.visible

        accessible.role: MUAccessible.Button
        accessible.name: Boolean(root.text) ? root.text : root.toolTipTitle
        accessible.description: root.toolTipDescription
        accessible.visualItem: root
        accessible.enabled: navCtrl.enabled

        onTriggered: {
            if (navCtrl.enabled && root.isClickOnKeyNavTriggered) {
                root.doClicked(null)
                navCtrl.notifyAboutControlWasTriggered()
            }
        }
    }

    Loader {
        id: backgroundLoader
        anchors.fill: parent

        sourceComponent: root.backgroundItem
    }

    Component {
        id: defaultBackgroundComponent

        Cell {
            id: background

            normalColor: root.normalColor
            highlightColor: root.hoverHitColor
            checkedColor: root.accentColor

            transparent: root.transparent
            checked: root.checked
            highlighted: root.hovered

            Rectangle {
                anchors.fill: parent
                anchors.margins: 2
                visible: root.isDefault
                color: "transparent"
                border.width: 1
                border.color: background.contentColor
            }

            NavigationFocusBorder {
                navigationCtrl: navCtrl
                drawOutsideParent: !root.drawFocusBorderInsideRect
            }
        }
    }

    Loader {
        id: contentLoader

        anchors.verticalCenter: parent ? parent.verticalCenter : undefined
        anchors.horizontalCenter: parent ? parent.horizontalCenter : undefined

        //! Texts and icons fade themselves
        opacity: root.enabled || !root.contentItem ? 1.0 : ui.theme.itemOpacityDisabled

        readonly property real itemImplicitWidth: (item as Item)?.implicitWidth ?? 0
        readonly property real itemImplicitHeight: (item as Item)?.implicitHeight ?? 0

        sourceComponent: root.contentItem ? root.contentItem : (root.isKey ? keyContentComponent : defaultContentComponent)
        readonly property Component defaultContentComponent: root.isVertical ? verticalContentComponent : horizontalContentComponent
    }

    Component {
        id: verticalContentComponent

        ColumnLayout {
            width: Math.min(implicitWidth, root.width)
            spacing: 4

            StyledIconLabel {
                Layout.alignment: Qt.AlignHCenter
                iconCode: root.icon
                font: root.iconFont
                color: root.isContentReversed ? root.contentColor : root.iconColor
                accentColor: root.isContentReversed ? root.contentColor : ui.theme.extra["icon_accent_color"]
                visible: !isEmpty && root.buttonType != FlatButton.TextOnly
            }

            StyledTextLabel {
                id: verticalTextLabel

                Layout.fillWidth: true
                Layout.alignment: Qt.AlignHCenter

                text: root.text
                color: root.contentColor
                font.family: root.textFont.family
                font.pixelSize: root.textFont.pixelSize
                font.weight: root.textFont.weight
                font.capitalization: Font.AllUppercase
                font.letterSpacing: 0.5
                wrapMode: Text.Wrap
                visible: !isEmpty && root.buttonType != FlatButton.IconOnly
            }
        }
    }

    Component {
        id: horizontalContentComponent

        RowLayout {
            width: Math.min(implicitWidth, root.width)
            spacing: 8

            StyledIconLabel {
                Layout.alignment: Qt.AlignVCenter
                iconCode: root.icon
                font: root.iconFont
                color: root.isContentReversed ? root.contentColor : root.iconColor
                accentColor: root.isContentReversed ? root.contentColor : ui.theme.extra["icon_accent_color"]
                visible: !isEmpty
            }

            StyledTextLabel {
                id: horizontalTextLabel

                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter

                text: root.text
                color: root.contentColor
                font.family: root.textFont.family
                font.pixelSize: root.textFont.pixelSize
                font.weight: root.textFont.weight
                font.capitalization: Font.AllUppercase
                font.letterSpacing: 0.5
                wrapMode: Text.Wrap
                visible: !isEmpty
            }
        }
    }

    Component {
        id: keyContentComponent

        Item {
            //! Doesn't depend on the width of the key, which depends on it
            implicitWidth: Math.max(Math.ceil(captionMetrics.advanceWidth) + 2, 2 * ui.theme.toolbarIconsFont.pixelSize)
            implicitHeight: keyColumn.implicitHeight

            width: root.icon !== IconCode.NONE ? Math.min(implicitWidth, root.width - 4) : root.width - 4
            height: implicitHeight

            TextMetrics {
                id: captionMetrics
                text: root.icon !== IconCode.NONE ? root.caption : ""
                font: captionLabel.font
            }

            ColumnLayout {
                id: keyColumn

                width: parent.width
                spacing: 0

                StyledIconLabel {
                    Layout.alignment: Qt.AlignHCenter

                    iconCode: root.icon
                    visible: !isEmpty
                    color: root.isContentReversed ? root.contentColor : root.iconColor
                    accentColor: root.isContentReversed ? root.contentColor : ui.theme.extra["icon_accent_color"]

                    //! The cut with the thin lines
                    font.family: root.iconFont.family === "MixoIcon" ? "MixoIcon Key" : root.iconFont.family
                    font.pixelSize: 2 * ui.theme.toolbarIconsFont.pixelSize
                }

                StyledTextLabel {
                    id: captionLabel

                    Layout.fillWidth: true

                    text: root.caption
                    visible: !isEmpty
                    color: root.contentColor
                    font.pixelSize: Math.max(9, ui.theme.bodyFont.pixelSize - 3)
                    font.capitalization: Font.AllUppercase
                    font.letterSpacing: 0.5
                    wrapMode: root.icon === IconCode.NONE ? Text.Wrap : Text.NoWrap
                    maximumLineCount: root.icon === IconCode.NONE ? 3 : 1
                }
            }
        }
    }

    states: [
        State {
            name: "ICON_ONLY"
            when: root.buttonType === FlatButton.IconOnly

            PropertyChanges {
                target: root
                implicitWidth: ui.theme.defaultButtonSize
                implicitHeight: ui.theme.defaultButtonSize
            }
        },

        State {
            name: "TEXT_ONLY"
            when: root.buttonType === FlatButton.TextOnly

            PropertyChanges {
                target: root
                implicitWidth: Math.max(contentLoader.itemImplicitWidth + 2 * root.margins,
                                        root.minWidth)
                implicitHeight: ui.theme.defaultButtonSize
            }
        },

        State {
            name: "HORIZONTAL"
            when: root.buttonType === FlatButton.Horizontal

            PropertyChanges {
                target: root
                implicitHeight: ui.theme.defaultButtonSize
            }
        },

        State {
            name: "VERTICAL"
            when: root.buttonType === FlatButton.Vertical

            PropertyChanges {
                target: root
                implicitHeight: 48
            }

        }
    ]

    MouseArea {
        id: mouseArea
        anchors.fill: parent

        enabled: root.enabled
        hoverEnabled: true

        onClicked: function(mouse) {
            root.navigation.requestActiveByInteraction()
            root.navigation.notifyAboutControlWasTriggered()

            root.doClicked(mouse)
        }

        onPressed: {
            ui.tooltip.hide(root, true)
        }

        onContainsMouseChanged: {
            if (!Boolean(root.toolTipTitle) || root.toolTipShowLocked) {
                return
            }

            if (mouseArea.containsMouse) {
                ui.tooltip.show(root, root.toolTipTitle, root.toolTipDescription, root.toolTipShortcut)
            } else {
                ui.tooltip.hide(root)
            }
        }
    }
}

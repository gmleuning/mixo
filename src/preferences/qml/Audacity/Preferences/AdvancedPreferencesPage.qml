/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
import QtQuick
import QtQuick.Layouts

import Muse.Ui
import Muse.UiComponents

import Audacity.Preferences

//! For tinkering: the values, the settings as text, the source of the interface, and a console
PreferencesPage {
    id: root

    contentFillsAvailableHeight: true

    //! Opens a tab by its name: "values", "text", "source", "console"
    property string tab: ""

    readonly property var tabNames: ["values", "text", "source", "console"]

    QtObject {
        id: prv

        property var loaded: ({})

        //! NOTE The text is made anew each time, because the other pages change what is in it
        function loadCurrent() {
            const index = tabBar.currentIndex
            if (!loaded[index] || root.tabNames[index] === "text") {
                loaded[index] = true
                stack.children[index].load()
            }
        }
    }

    onVisibleChanged: {
        if (visible) {
            prv.loadCurrent()
        }
    }

    Component.onCompleted: {
        const tab = root.tab || (sourceTab.hasStartupError ? "source" : "values")
        tabBar.currentIndex = Math.max(root.tabNames.indexOf(tab), 0)
        if (visible) {
            prv.loadCurrent()
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 12

        StyledTabBar {
            id: tabBar
            Layout.fillWidth: true
            spacing: 4

            onCurrentIndexChanged: {
                if (root.visible) {
                    prv.loadCurrent()
                }
            }

            StyledTabButton {
                text: qsTrc("preferences", "All values")
                navigation.panel: tabsPanel
                navigation.order: 1
            }
            StyledTabButton {
                text: qsTrc("preferences", "As text")
                navigation.panel: tabsPanel
                navigation.order: 2
            }
            StyledTabButton {
                text: qsTrc("preferences", "Interface source")
                navigation.panel: tabsPanel
                navigation.order: 3
            }
            StyledTabButton {
                text: qsTrc("preferences", "Console")
                navigation.panel: tabsPanel
                navigation.order: 4
            }

            NavigationPanel {
                id: tabsPanel
                name: "AdvancedTabs"
                section: root.navigationSection
                order: root.navigationOrderStart + 1
                direction: NavigationPanel.Horizontal
            }
        }

        StackLayout {
            id: stack
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: tabBar.currentIndex

            AdvancedValuesTab {
                navigationSection: root.navigationSection
                navigationOrderStart: root.navigationOrderStart + 10
            }

            AdvancedTextTab {
                navigationSection: root.navigationSection
                navigationOrderStart: root.navigationOrderStart + 20
                onApplied: root.applyRequested(false)
            }

            AdvancedSourceTab {
                id: sourceTab
                navigationSection: root.navigationSection
                navigationOrderStart: root.navigationOrderStart + 30
                onRestartRequested: root.restartRequested()
            }

            AdvancedConsoleTab {
                navigationSection: root.navigationSection
                navigationOrderStart: root.navigationOrderStart + 40
            }
        }
    }
}

/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
import QtQuick

import Muse.Ui
import Muse.UiComponents

//! A small text field that gives its text only when it is done: with Enter, or when something else gets the focus
TextInputField {
    id: root

    property string value: ""

    signal entered(var text)

    //! Show the value again, when what was entered makes no sense
    function restore() {
        inputField.text = Qt.binding(() => root.value)
    }

    implicitHeight: 24
    textSidePadding: 6
    currentText: value

    onTextEditingFinished: function (newTextValue) {
        if (newTextValue !== root.value) {
            root.entered(newTextValue)
        }
    }
}

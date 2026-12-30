// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

// One field of the IP settings pages: its label in the help role, the field and its error below
// (InputField.persistentError, docs/design-system.md "Forms saved with Save"). An address field (numeric) gets the
// numeric keypad and a validator that refuses a fourth dot and a number above 255; a host name field the normal
// keyboard. A list entry can have a remove button at its end.
//
// The value lives in IpSettings: it is shown through a Binding (the keyboard overlay writes the field's text, which
// would break a plain binding) and goes back with IpSettings.setValue() when the overlay closes, which is also when the
// field counts as left (IpSettings.leaveField()). The host chains the focus through `focusItem` / `removeButton` and
// sets navUp / navDown and nextField.
//
// The d-pad stops on the field (`focusItem` is the field's frame, not its text input); OK or a tap opens the keyboard
// overlay with openKeyboard(), and "Next" of the keypad opens it for the next field. The text input of the field never
// takes the focus: on a settings page, which manages its focus, the page would take the focus back to it while the
// overlay opens and close the overlay again (main.qml, keyboardInputField.show()). When the overlay closes, the frame
// takes the focus back.

import QtQuick 2.15

import IpSettings 1.0

import "qrc:/components" as Components

Item {
    id: ipField
    width: parent ? parent.width : 0
    height: labelText.height + 10 + input.height + input.persistentErrorHeight

    // the IpSettings field name, e.g. "address" or "formDns.1"
    property string field: ""
    property string value: ""
    property alias label: labelText.text
    property alias placeholderText: input.inputField.placeholderText
    property bool numeric: true
    property bool removable: false

    property Item navUp: null
    property Item navDown: null
    // the field "Next" of the keypad continues with
    property Item nextField: null

    readonly property Item focusItem: input
    readonly property alias removeButton: removeButton
    readonly property alias input: input

    signal removeRequested()

    function openKeyboard() {
        IpSettings.activeField = ipField.field;
        keyboardInputField.show(input, labelText.text);
    }

    Text {
        id: labelText
        width: parent.width
        wrapMode: Text.WordWrap
        color: colors.textSecondary
        font: fonts.help()
    }

    // four numbers from 0 to 255 separated by dots, and every beginning of one
    RegularExpressionValidator {
        id: addressValidator
        regularExpression: /^((25[0-5]|2[0-4]\d|1\d\d|[1-9]?\d)\.){0,3}(25[0-5]|2[0-4]\d|1\d\d|[1-9]?\d)?$/
    }

    Components.InputField {
        id: input
        width: parent.width - (ipField.removable ? removeButton.width + 10 : 0)
        anchors { top: labelText.bottom; topMargin: 10 }
        label: labelText.text
        persistentError: IpSettings.errors[ipField.field] !== undefined ? IpSettings.errors[ipField.field] : ""
        nextField: ipField.nextField
        navUp: ipField.navUp
        navDown: ipField.removable ? removeButton : ipField.navDown
        inputField.inputMethodHints: ipField.numeric ? (Qt.ImhFormattedNumbersOnly | Qt.ImhNoPredictiveText)
                                                     : (Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                                                        | Qt.ImhPreferLowercase)
        inputField.validator: ipField.numeric ? addressValidator : null

        onEdited: {
            IpSettings.setValue(ipField.field, input.inputValue);
            IpSettings.leaveField(ipField.field);
            // deferred: the OK that closed the overlay is still on its way and would open it again
            Qt.callLater(function() { input.forceActiveFocus(); });
        }

        Keys.onReturnPressed: {
            // deferred: the key press is still on its way (docs/key-navigation.md, section 1)
            Qt.callLater(ipField.openKeyboard);
            event.accepted = true;
        }

        // the frame has the focus while the d-pad is on the field (the text input has it while typing)
        Components.Selectable {
            selected: input.activeFocus
        }

        // over the field's own touch area, which would focus the text input
        Components.HapticMouseArea {
            anchors.fill: parent
            onClicked: {
                input.forceActiveFocus();
                ipField.openKeyboard();
            }
        }
    }

    Binding {
        target: input.inputField
        property: "text"
        value: ipField.value
    }

    // removes the entry: a tap or OK while it has the focus
    Item {
        id: removeButton
        width: 80; height: 80
        visible: ipField.removable
        anchors { right: parent.right; top: input.top }

        KeyNavigation.up: input
        KeyNavigation.down: ipField.navDown

        Components.Selectable {
            selected: removeButton.activeFocus
        }

        Components.Icon {
            anchors.centerIn: parent
            icon: "uc:xmark"
            size: 60
            color: colors.textPrimary
        }

        Components.HapticMouseArea {
            anchors.fill: parent
            onClicked: ipField.removeRequested()
        }

        Keys.onReturnPressed: {
            ipField.removeRequested();
            event.accepted = true;
        }
    }
}

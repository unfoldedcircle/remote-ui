// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 INPUT FIELD COMPONENT
 This is a text input field that can be used to get text input

 ********************************************************************
 CONFIGURABLE PROPERTIES AND OVERRIDES:
 ********************************************************************
 - width
 - placeHolderText
 - onAccepted

 ********************************************************************
 FUNCTIONS:
 ********************************************************************
 It provides isEmpty function to check if the input is empty or not.
 Calling this function automatically triggers the error animation.

 showError function display the error message for 2 s; persistentError keeps one until the host clears it
**/

import QtQuick 2.15
import QtQuick.Controls 2.15

import Haptic 1.0

import "qrc:/components" as Components

Rectangle {
    id: inputFieldContainer
    width: parent.width; height: 80
    color: colors.dark
    border { color: colors.light; width: 0 }
    radius: ui.cornerRadiusLarge

    property alias inputField: inputField
    property alias inputValue: inputField.text
    property string errorMsg: qsTr("Input field is empty")
    property bool password: false

    property string label: ""
    property bool moveInput: true

    // An error that stays while it is set: red border and the message below the field, for a form that checks its
    // values at the field (the IP settings). showError() keeps its 2 s error. The host makes room for the message,
    // persistentErrorHeight high, below the field.
    property string persistentError: ""
    readonly property real persistentErrorHeight: persistentError !== "" ? errorText.height + 5 : 0
    property bool _persistentErrorShown: false

    // The next field of a form: OK or the keypad's "Next" in the on-screen keyboard overlay moves there.
    property Item nextField: null

    // the on-screen keyboard overlay wrote the edited value back to this field
    signal edited()

    onPersistentErrorChanged: {
        if (persistentError !== "") {
            // the haptic error when the error appears, not on every check
            if (!_persistentErrorShown) {
                Haptic.play(Haptic.Error);
            }
            _persistentErrorShown = true;
            errorResetTimer.stop();
            errorText.text = persistentError;
            inputFieldContainer.border.width = 2;
            inputFieldContainer.border.color = colors.red;
            errorText.opacity = 1;
        } else if (_persistentErrorShown) {
            _persistentErrorShown = false;
            inputFieldContainer.border.width = inputField.focus ? 1 : 0;
            inputFieldContainer.border.color = colors.light;
            errorText.opacity = 0;
        }
    }

    // Neighbours in a keypad focus chain. An attached property (KeyNavigation) can only be set on
    // the item that declares it, so a form sets these instead of inputField.KeyNavigation.*.
    // DPAD_MIDDLE on the field is its Return key and submits through inputField.onAccepted.
    // Left and right move the caret first: the field hands them to navLeft / navRight only at the
    // start / end of its text (QQuickTextInput::keyPressEvent ignores them there).
    property Item navUp: null
    property Item navDown: null
    property Item navLeft: null
    property Item navRight: null

    // bring the on-screen keyboard up whenever the field gains the focus (a form walked with the
    // d-pad); Button / Switch / Checkbox hide it again when they take the focus
    property bool keyboardFollowsFocus: false

    Component.onCompleted: {
        if (inputField.echoMode === TextInput.Password) {
            inputFieldContainer.password = true;
        }
    }

    function isEmpty() {
        if (inputField.text == "") {
            inputFieldContainer.border.color = colors.red;
            errorText.opacity = 1;
            errorResetTimer.start();
            return true;
        } else {
            return false;
        }
    }

    function showError(message = "") {
        Haptic.play(Haptic.Error);

        if (message !== "") {
            errorText.text = message;
        } else {
            errorText.text = errorMsg;
        }

        inputFieldContainer.border.width = 2;
        inputFieldContainer.border.color = colors.red;
        errorText.opacity = 1;
        errorResetTimer.start();
    }

    function focus() {
        inputField.focus = true;
        inputField.forceActiveFocus();
    }

    Behavior on border.color {
        ColorAnimation { duration: 300 }
    }

    Behavior on border.width {
        NumberAnimation { duration: 300 }
    }

    Connections {
        target: keyboard

        function onClosed() {
            // A form that manages its focus (ButtonNavigation.manageFocus) hands a focus that left its
            // controls back to the control the user was last on, this field, and a field that follows
            // the focus would bring the keyboard right back up: the hide key did nothing in the WiFi
            // password dialog. The container keeps the focus instead and passes the d-pad on.
            if (inputFieldContainer.keyboardFollowsFocus && inputField.activeFocus) {
                inputFieldContainer.forceActiveFocus();
            } else {
                inputField.focus = false;
            }
        }
    }

    KeyNavigation.up: inputFieldContainer.navUp
    KeyNavigation.down: inputFieldContainer.navDown
    KeyNavigation.left: inputFieldContainer.navLeft
    KeyNavigation.right: inputFieldContainer.navRight

    Components.Selectable {
        selected: inputField.activeFocus
        radius: inputFieldContainer.radius
    }

    TextField {
        id: inputField
        cursorVisible: false
        width: parent.width - 20 - (inputFieldContainer.password ? 60 : 0); height: parent.height
        anchors { verticalCenter: parent.verticalCenter; left: parent.left; leftMargin: 10 }
        color: colors.offwhite
        font: fonts.secondaryFont(30)

        background: Rectangle {
            color: colors.transparent
            border.width: 0
        }

        passwordCharacter: "•"

        KeyNavigation.up: inputFieldContainer.navUp
        KeyNavigation.down: inputFieldContainer.navDown
        KeyNavigation.left: inputFieldContainer.navLeft
        KeyNavigation.right: inputFieldContainer.navRight

        onFocusChanged: {
            inputFieldContainer.border.width = inputFieldContainer.persistentError !== "" ? 2 : (focus ? 1 : 0);
            if (focus && inputFieldContainer.moveInput){
                keyboardInputField.show(inputFieldContainer, label);
            }
        }

        onActiveFocusChanged: {
            if (activeFocus && inputFieldContainer.keyboardFollowsFocus) {
                keyboard.show();
            }
        }
    }

    Text {
        id: errorText
        width: inputField.width
        wrapMode: Text.WordWrap
        // a persistent error states what to enter instead (an address range), which takes a third line
        maximumLineCount: inputFieldContainer.persistentError !== "" ? 3 : 2
        elide: Text.ElideRight
        color: colors.red
        opacity: 0
        text: qsTr(errorMsg)
        anchors { left: parent.left; top: inputField.bottom; bottomMargin: 5 }
        font: fonts.caption()

        Behavior on opacity {
            NumberAnimation { duration: 300 }
        }
    }

    Timer {
        id: errorResetTimer
        interval: 2000
        repeat: false
        running: false

        onTriggered: {
            // a persistent error is shown again once the transient one is over
            if (inputFieldContainer.persistentError !== "") {
                errorText.text = inputFieldContainer.persistentError;
                return;
            }
            inputFieldContainer.border.width = 0;
            inputFieldContainer.border.color = colors.light;
            errorText.opacity = 0;
        }
    }

    MouseArea {
        anchors.fill: parent
        onClicked: {
            inputField.forceActiveFocus();
            keyboard.show();
        }
    }

    Components.Icon {
        id: passwordIcon
        color: inputField.echoMode === TextInput.Password ? colors.light : colors.offwhite
        opacity: 0.5
        icon: "uc:eye"
        anchors { verticalCenter: inputField.verticalCenter; right: parent.right; rightMargin: 10 }
        size: 60
        visible: inputFieldContainer.password

        Components.HapticMouseArea {
            anchors.fill: parent
            onClicked: {
                if (inputField.echoMode === TextInput.Password) {
                    inputField.echoMode = TextInput.Normal;
                } else {
                    inputField.echoMode = TextInput.Password;
                }
            }
        }
    }
}

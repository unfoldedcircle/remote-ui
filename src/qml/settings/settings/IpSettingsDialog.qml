// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

// A dialog of the IP settings pages (openspec network-ip-settings, design D8): a title, a message, an optional value in
// the value role (an address) and up to two actions, "secondary" left and "primary" right. "Not applied" needs two
// actions besides closing, which the actionable notification does not offer, so the pages ask with this dialog:
// "Reconnect WiFi?", "Not applied", "Apply without checking?" and the applied screen, which has no action and closes
// after `autoCloseMs` or on any key or tap.
//
// It owns the input while it is open; BACK, HOME and the close target dismiss it (dismissed()). The buttons are a
// focus chain (LEFT / RIGHT), the initial one is the primary action unless `startOnSecondary` (a confirmation of a
// risky action starts on Cancel).

import QtQuick 2.15
import QtQuick.Controls 2.15

import "qrc:/components" as Components

Popup {
    id: ipDialog
    width: parent.width; height: parent.height
    opacity: 0
    modal: false
    closePolicy: Popup.NoAutoClose
    padding: 0

    property string title: ""
    property string message: ""
    property string value: ""
    property string primaryText: ""
    property string primaryVariant: "primary"
    property string secondaryText: ""
    property bool startOnSecondary: false
    // > 0: the dialog closes by itself after this time, and on any key or tap
    property int autoCloseMs: 0

    readonly property bool hasActions: primaryText !== "" || secondaryText !== ""

    signal primary()
    signal secondary()
    signal dismissed()

    function show() {
        buttonNavigation.lastFocusItem = null;
        ipDialog.open();
    }

    // closes the dialog and runs the action once it is gone, so a dialog it opens takes the input after this one
    function finish(action) {
        ipDialog.close();
        Qt.callLater(action);
    }

    enter: Transition {
        PropertyAnimation { properties: "opacity"; from: 0.0; to: 1.0; easing.type: Easing.OutExpo; duration: 300 }
    }

    exit: Transition {
        PropertyAnimation { properties: "opacity"; from: 1.0; to: 0.0; easing.type: Easing.OutExpo; duration: 300 }
    }

    onOpened: {
        buttonNavigation.takeControl();
        if (ipDialog.autoCloseMs > 0) {
            autoCloseTimer.restart();
        }
    }

    onClosed: {
        autoCloseTimer.stop();
        buttonNavigation.releaseControl();
    }

    background: Rectangle {
        anchors.fill: parent
        color: colors.bg
    }

    Timer {
        id: autoCloseTimer
        interval: ipDialog.autoCloseMs > 0 ? ipDialog.autoCloseMs : 1000
        onTriggered: ipDialog.finish(function() { ipDialog.dismissed(); })
    }

    // a dialog without actions closes on a tap
    MouseArea {
        anchors.fill: parent
        enabled: !ipDialog.hasActions
        onClicked: ipDialog.finish(function() { ipDialog.dismissed(); })
    }

    Components.ButtonNavigation {
        id: buttonNavigation
        manageFocus: true
        initialFocusItem: ipDialog.startOnSecondary && secondaryButton.visible
                          ? secondaryButton : (primaryButton.visible ? primaryButton : null)

        function closeWithoutActions() {
            if (!ipDialog.hasActions) {
                ipDialog.finish(function() { ipDialog.dismissed(); });
            }
        }

        // the buttons react to OK and the arrows themselves (focus chain); without buttons every key closes
        defaultConfig: {
            "BACK": {
                "pressed": function() {
                    ipDialog.finish(function() { ipDialog.dismissed(); });
                }
            },
            "HOME": {
                "pressed": function() {
                    ipDialog.finish(function() { ipDialog.dismissed(); });
                }
            },
            "DPAD_MIDDLE": { "pressed": function() { buttonNavigation.closeWithoutActions(); } },
            "DPAD_UP": { "pressed": function() { buttonNavigation.closeWithoutActions(); } },
            "DPAD_DOWN": { "pressed": function() { buttonNavigation.closeWithoutActions(); } },
            "DPAD_LEFT": { "pressed": function() { buttonNavigation.closeWithoutActions(); } },
            "DPAD_RIGHT": { "pressed": function() { buttonNavigation.closeWithoutActions(); } }
        }
    }

    Components.FormDialog {
        id: dialog
        title: ipDialog.title
        description: ipDialog.message
        goBack: function() {
            ipDialog.finish(function() { ipDialog.dismissed(); });
        }

        Text {
            width: parent.width
            visible: ipDialog.value !== ""
            text: ipDialog.value
            wrapMode: Text.WrapAnywhere
            horizontalAlignment: Text.AlignHCenter
            color: colors.textPrimary
            font: fonts.value()
        }

        buttons: [
            Components.Button {
                id: secondaryButton
                visible: ipDialog.secondaryText !== ""
                text: ipDialog.secondaryText
                width: primaryButton.visible ? dialog.buttonWidth : dialog.width - 40
                variant: "secondary"
                trigger: function() {
                    ipDialog.finish(function() { ipDialog.secondary(); });
                }

                KeyNavigation.right: primaryButton
            },
            Components.Button {
                id: primaryButton
                visible: ipDialog.primaryText !== ""
                text: ipDialog.primaryText
                width: secondaryButton.visible ? dialog.buttonWidth : dialog.width - 40
                variant: ipDialog.primaryVariant
                trigger: function() {
                    ipDialog.finish(function() { ipDialog.primary(); });
                }

                KeyNavigation.left: secondaryButton
            }
        ]
    }
}

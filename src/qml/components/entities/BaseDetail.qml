// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.Controls 2.15

import Entity.Controller 1.0
import Haptic 1.0

import Integration.Controller 1.0

import "qrc:/components" as Components

Rectangle {
    id: entityBaseDetailContainer
    color: colors.black
    width: parent.width
    height: parent.height

    signal closed()

    state: "closed"

    states: [
        State {
            name: "open"
            PropertyChanges {target: iconClose; opacity: 1 }
            PropertyChanges {target: entityBaseDetailContainer; y: 0 }
        },
        State {
            name: "closed"
            PropertyChanges {target: iconClose; opacity: 0 }
            PropertyChanges {target: entityBaseDetailContainer; y: entityBaseDetailContainer.height }
        }
    ]

    transitions: [
        Transition {
            to: "open"
            SequentialAnimation {
                ParallelAnimation {
                    PropertyAction { target: containerMain.item; property: "state"; value: "hidden" }
                    PropertyAnimation { target: entityBaseDetailContainer; properties: "y"; easing.type: Easing.OutExpo; duration: entityBaseDetailContainer.skipAnimation ? 0 : 300 }
                }
                PropertyAnimation { target: iconClose; properties: "opacity"; easing.type: Easing.OutExpo; duration: entityBaseDetailContainer.skipAnimation ? 0 : 300 }
                PauseAnimation { duration: 500 }
            }
        },
        Transition {
            to: "closed"
            SequentialAnimation {
                PauseAnimation { duration: entityBaseDetailContainer.skipAnimation ? 300 : 0 }
                ParallelAnimation {
                    PropertyAnimation { target: entityBaseDetailContainer; properties: "y"; easing.type: Easing.InExpo; duration: 300 }
                    PropertyAnimation { target: iconClose; properties: "opacity"; easing.type: Easing.InExpo; duration: 200 }
                    ScriptAction { script: entityBaseDetailContainer.restoreMainScreen() }
                }
            }

            onRunningChanged: {
                if ((state == "closed") && (!running))
                    entityBaseDetailContainer.closed();
            }
        }
    ]

    property string entityId
    property QtObject entityObj
    // The integration of the entity is not connected. The title shows it in its status row (TitleStatus),
    // next to the WiFi and battery icons, not on top of them. The integration objects are dropped and
    // loaded again after a reconnect: null in between.
    readonly property bool integrationDisconnected: integrationObj ? integrationObj.state != "connected" && integrationObj.state != "" : false

    property QtObject integrationObj: QtObject {
        property string state
    }

    property bool skipAnimation: false
    property var overrideConfig: ([])

    // The main screen was not hidden when this screen opened. Every entity screen hides the main screen while it is
    // open. One opened on top of another screen (skipAnimation: an entity of an activity's menu) shows it again on
    // closing only if it found it shown; otherwise the screen below hid it and shows it again when it closes. That
    // screen may have closed first (an activity turned off from its POWER button while an entity of its menu is open),
    // or may never have hidden it (a settings page): hiding it again left a black screen that no key and no touch left.
    property bool mainScreenShown: true

    function restoreMainScreen() {
        const mainScreen = containerMain.item;

        if (entityBaseDetailContainer.skipAnimation) {
            console.info("Entity screen on top of another screen closed:", entityBaseDetailContainer.entityId,
                         entityBaseDetailContainer.mainScreenShown ? "- showing the main screen"
                                                                   : "- the main screen stays hidden");
        }

        if (!mainScreen || (entityBaseDetailContainer.skipAnimation && !entityBaseDetailContainer.mainScreenShown)) {
            return;
        }

        mainScreen.state = "visible";
    }

    /**
      Whether the screen may still send a command. An unavailable entity accepts none, except while
      the remote is coming back from a wakeup, when every entity carries that state until they have
      been reloaded - see src/ui/entity/entityCommandPolicy.h for the rule. Read as a binding, from
      the two properties the rule is made of, so that it follows both of them.
      */
    readonly property bool acceptsCommands: (entityObj ? entityObj.state != 0 : false) || EntityController.resumePending

    // The entity was deleted while its screen is open (in the web-configurator, or by its integration): nothing is
    // left to show or control, the screen closes. entityObj is null from then on.
    onEntityObjChanged: {
        if (!entityBaseDetailContainer.entityObj && entityBaseDetailContainer.state == "open") {
            console.info("Entity of the open screen deleted:", entityBaseDetailContainer.entityId);
            entityBaseDetailContainer.close();
        }
    }

    property alias iconClose: iconClose
    property alias buttonNavigation: buttonNavigation

    function open(skipAnimation = false) {
        // get the latest entity data from the core
        EntityController.refreshEntity(entityId);

        buttonNavigation.takeControl();
        entityBaseDetailContainer.mainScreenShown = !containerMain.item || containerMain.item.state !== "hidden";
        entityBaseDetailContainer.skipAnimation = skipAnimation;
        entityBaseDetailContainer.state = "open";
    }

    // a button that is still held: its release doesn't reach the closed screen
    Component.onDestruction: EntityController.endHeldButtons()

    function close() {
        EntityController.endHeldButtons();
        entityBaseDetailContainer.state = "closed";
//        buttonNavigation.releaseControl();

        if (entityBaseDetailContainer.skipAnimation) {
            entityBaseDetailContainer.closed();
        }
    }

    Components.ButtonNavigation {
        id: buttonNavigation
        repeatByButton: true
        defaultConfig: {
            "BACK": {
                "pressed": function() {
                    if (entityBaseDetailContainer.state == "open") {
                        entityBaseDetailContainer.close();
                    }
                },
                "long_press": function() {
                    if (entityBaseDetailContainer.state == "open") {
                        entityBaseDetailContainer.close();
                    }
                }
            },
            "HOME": {
                "pressed": function() {
                    if (entityBaseDetailContainer.state == "open") {
                        entityBaseDetailContainer.close();
                    }
                },
                "long_press": function() {
                    if (entityBaseDetailContainer.state == "open") {
                        entityBaseDetailContainer.close();
                    }
                }
            }
        }
        // An unavailable entity accepts no command. Every key that sends one is declared by the
        // screen itself, in overrideConfig, so dropping that config while the entity is unavailable
        // blocks them all - including the BACK / HOME overrides of the media player screens, which
        // then fall back to the handlers above and always leave the screen. The overlay on top says
        // why nothing happens, so a refused key needs no notification of its own here.
        overrideConfig: entityBaseDetailContainer.acceptsCommands ? entityBaseDetailContainer.overrideConfig : ({})
    }

    Components.Icon {
        id: iconClose
        color: colors.offwhite
        opacity: 0
        icon: "uc:xmark"
        anchors { right: parent.right; top: parent.top; topMargin: 5 }
        size: 70
        z: 1000

        Components.HapticMouseArea {
            width: parent.width + 20; height: parent.height + 20
            anchors.centerIn: parent
            enabled: entityBaseDetailContainer.state == "open"
            onClicked: {
                entityBaseDetailContainer.close();
            }
        }
    }


    Rectangle {
        id: unavailableOverlay
        color: colors.black
        opacity: entityObj && entityObj.state == 0 ? 0.85 : 0
        anchors { top: iconClose.bottom; bottom: parent.bottom; left: parent.left; right: parent.right }
        z: 2000

        onOpacityChanged: {
            if (unavailableOverlay.opacity == 0) {
                showUnavailableIconTimer.stop();
                unavailableOverlayIcon.visible = false;
            } else {
                showUnavailableIconTimer.start();
            }
        }

        Timer {
            id: showUnavailableIconTimer
            repeat: false
            running: false
            interval: 1000

            onTriggered: {
                unavailableOverlayIcon.visible = true;
            }
        }

        MouseArea {
            enabled: unavailableOverlay.opacity != 0
            anchors.fill: parent
        }

        Components.Icon {
            id: unavailableOverlayIcon
            color: colors.red
            anchors.centerIn: parent
            icon: "uc:ban"
            size: 120
            visible: false
        }

        Text {
            visible: unavailableOverlayIcon.visible
            text: qsTr("Entity unavailable")
            width: parent.width - 40
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WrapAtWordBoundaryOrAnywhere
            maximumLineCount: 2
            elide: Text.ElideRight
            color: colors.red
            font: fonts.primaryFont(30)
            lineHeight: 0.8
            anchors { horizontalCenter: parent.horizontalCenter; top: unavailableOverlayIcon.bottom; topMargin: 20 }
        }
    }
}

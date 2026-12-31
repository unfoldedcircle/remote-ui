// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

// The fullscreen video stream of a video stream entity (core-api entity_video_stream.md "Fullscreen video stream"):
// opened by a tap on its tile or widget, or by the `open` command (main.qml openWebView()). A tap on the picture shows
// or hides the controls: turn the picture and close.
//
// Buttons: BACK closes, HOME closes the screen below as well, OK tries again after a failure. Every other button keeps
// the button mapping of the screen below: of the activity, else of the main screen's page header.

import QtQuick 2.15

import Power 1.0
import WebView.Controller 1.0

import "qrc:/components" as Components
import "qrc:/components/entities" as EntityComponents

EntityComponents.BaseDetail {
    id: videoScreen

    // the screen this one was opened on top of (an activity screen)
    property Item underlyingScreen: null
    // HOME was pressed: main.qml closes the screen below as well
    property bool closeToHome: false
    // close after this many seconds, 0: not. A touch or a button cancels it.
    property int duration: 0
    property bool landscape: entityObj ? entityObj.landscape : false
    property bool controlsShown: false

    readonly property bool failed: pageLoader.item !== null && pageLoader.item.failed

    // The `open` command while this screen is open: the same video stream stays, another one replaces it.
    function showEntity(obj, seconds) {
        if (obj.id !== videoScreen.entityId) {
            videoScreen.entityId = obj.id;
            videoScreen.entityObj = obj;
            videoScreen.landscape = obj.landscape;
            videoScreen.duration = 0;
            WebViewController.fullscreenEntityId = obj.id;
        }
        if (seconds > 0) {
            videoScreen.duration = seconds;
            closeTimer.restart();
        }
    }

    function closeScreen() {
        if (videoScreen.state == "open") {
            videoScreen.close();
        }
    }

    function userInput() {
        videoScreen.duration = 0;
        awakeTimer.restart();
    }

    function keyConfig() {
        const page = containerMain.item ? containerMain.item.currentPage : null;
        const below = !underlyingScreen ? (page ? page.headerButtonConfig() : null)
                                        : underlyingScreen.buttonNavigation
                                          ? underlyingScreen.buttonNavigation.overrideConfig : null;
        const config = Object.assign({}, below);
        delete config["BACK"];
        delete config["HOME"];
        if (!underlyingScreen && config["POWER"]) {
            // the "Turn off" menu of the page header, which is hidden behind this screen
            config["POWER"] = { "pressed": function() { below["POWER"].pressed(turnOffMenu); } };
        }
        if (videoScreen.failed) {
            config["DPAD_MIDDLE"] = { "pressed": function() { pageLoader.item.connectStream(); } };
        }
        return config;
    }

    overrideConfig: keyConfig()

    Component.onCompleted: {
        iconClose.visible = Qt.binding(function() { return controls.visible; });
        WebViewController.fullscreenEntityId = videoScreen.entityId;
        videoScreen.buttonNavigation.extendDefaultConfig({
            "BACK": {
                "pressed": function() { videoScreen.closeScreen(); }
            },
            "HOME": {
                "pressed": function() {
                    videoScreen.closeToHome = true;
                    videoScreen.closeScreen();
                }
            }
        });
    }

    function releaseFullscreen() {
        if (WebViewController.fullscreenEntityId === videoScreen.entityId) {
            WebViewController.fullscreenEntityId = "";
        }
    }

    onClosed: videoScreen.releaseFullscreen()
    // dropped without closing (another screen replaced it)
    Component.onDestruction: videoScreen.releaseFullscreen()

    Connections {
        target: WebViewController

        function onCloseRequested(entityId) {
            if (entityId === videoScreen.entityId) {
                videoScreen.closeScreen();
            }
        }
    }

    Connections {
        target: ui.inputController

        function onKeyPressed(key) {
            videoScreen.userInput();
        }
    }

    Connections {
        target: Power

        // the user turned the display on
        function onWindowShownChanged() {
            awakeTimer.restart();
        }
    }

    Timer {
        id: closeTimer
        interval: videoScreen.duration * 1000
        running: videoScreen.duration > 0
        onTriggered: videoScreen.closeScreen()
    }

    // runs for keep_awake seconds after the last touch or button
    Timer {
        id: awakeTimer
        interval: videoScreen.entityObj ? videoScreen.entityObj.keepAwake * 1000 : 0
        running: true
    }

    Timer {
        // the display is dimmed after half of its timeout, which is at least 10 s, and stays so: also while the stream
        // connects
        interval: 3000
        repeat: true
        triggeredOnStart: true
        running: videoScreen.state == "open"
                 && (closeTimer.running || (awakeTimer.running && pageLoader.item !== null && pageLoader.item.active
                                            && !videoScreen.failed))
        onTriggered: Power.keepDisplayOn()
    }

    // below the page: the picture takes no touch, the buttons of a failure do
    Components.HapticMouseArea {
        anchors.fill: parent
        onPressed: videoScreen.userInput()
        onClicked: videoScreen.controlsShown = !videoScreen.controlsShown
    }

    Loader {
        id: pageLoader
        anchors.centerIn: parent
        width: videoScreen.landscape ? parent.height : parent.width
        height: videoScreen.landscape ? parent.width : parent.height
        rotation: videoScreen.landscape ? 90 : 0
        active: ui.videoAvailable
        source: "qrc:/components/VideoStreamPage.qml"

        onLoaded: {
            // before entityObj, which connects
            pageLoader.item.shown = Qt.binding(function() { return videoScreen.state == "open"; });
            pageLoader.item.entityObj = Qt.binding(function() { return videoScreen.entityObj; });
            pageLoader.item.retried.connect(videoScreen.userInput);
        }
    }

    Text {
        anchors.centerIn: parent
        width: parent.width - 40
        visible: !pageLoader.active
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        color: colors.textSecondary
        font: fonts.prose()
        //: Fullscreen video stream of a video stream entity, on a remote whose firmware can't play video streams
        text: qsTr("This remote cannot show video streams")
    }

    // the close button on the right is the one of BaseDetail
    Item {
        id: controls
        objectName: "controls"
        width: parent.width; height: 80
        visible: videoScreen.controlsShown || videoScreen.failed || !videoScreen.acceptsCommands

        Components.Dim {
            anchors.fill: parent
        }

        // the bar around the buttons does nothing
        MouseArea {
            anchors.fill: parent
        }

        Components.ButtonIcon {
            objectName: "turnButton"
            icon: "uc:rotate-right"
            trigger: function() {
                videoScreen.userInput();
                videoScreen.landscape = !videoScreen.landscape;
            }
        }
    }

    // the "Turn off" menu of POWER, opened from a profile page (keyConfig())
    Components.PopupMenu {
        id: turnOffMenu
    }
}

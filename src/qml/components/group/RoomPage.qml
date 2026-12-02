// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.Controls 2.15

import Group.Controller 1.0
import Haptic 1.0

import "qrc:/components" as Components

/**
 * A group opened as a page of its own, rather than inside the list (casa-home-screen, D3).
 *
 * It is the open group tile promoted: the same entity rows, the same quick actions, the same long
 * press to an entity's screen. What it adds is a page's worth of room, a title and three ways out -
 * BACK, the close control, and pulling the list down past its top, which is how the main screen's
 * own menu is reached and so the gesture a thumb already knows.
 *
 * One input idiom (ADR 0007): up and down walk the rows and stop at the ends. Nothing here scrolls
 * sideways and nothing here is a focus chain.
 */
Rectangle {
    id: roomPage
    width: parent.width; height: parent.height
    color: colors.bg

    property string groupId: ""
    property string groupName: ""
    readonly property QtObject groupObj: groupId !== "" ? GroupController.get(groupId) : null

    /// How far the list has to be pulled past its top before letting go closes the page.
    readonly property int pullToClose: 120

    signal closed

    state: "hidden"

    states: [
        State { name: "hidden"; PropertyChanges { target: roomPage; opacity: 0; y: 40 } },
        State { name: "visible"; PropertyChanges { target: roomPage; opacity: 1; y: 0 } }
    ]

    transitions: [
        Transition {
            to: "hidden"
            SequentialAnimation {
                PropertyAnimation { target: roomPage; properties: "opacity, y"
                                    easing.type: Easing.InExpo; duration: 200 }
                ScriptAction { script: roomPage.closed() }
            }
        },
        Transition {
            to: "visible"
            SequentialAnimation {
                PropertyAnimation { target: roomPage; properties: "opacity, y"
                                    easing.type: Easing.OutExpo; duration: 300 }
                ScriptAction { script: buttonNavigation.takeControl() }
            }
        }
    ]

    function open() {
        state = "visible";
    }

    function close() {
        buttonNavigation.releaseControl();
        state = "hidden";
    }

    // The core can empty or delete this group while it is open. Either way there is nothing left to
    // show, so the page goes without an error - the groups spec shows none for a failed group load
    // either (casa-home, "The group is emptied while the room page is open").
    Connections {
        target: roomPage.groupObj
        ignoreUnknownSignals: true

        function onGroupItemsChanged() {
            if (!roomPage.groupObj || roomPage.groupObj.groupItems().count === 0) {
                roomPage.close();
            }
        }
    }

    onGroupObjChanged: {
        if (roomPage.state === "visible" && !roomPage.groupObj) {
            roomPage.close();
        }
    }

    Components.TitleBar {
        id: titleBar
        text: roomPage.groupName
        action: "close"

        onActionTriggered: roomPage.close()
    }

    ListView {
        id: rows
        anchors { top: titleBar.bottom; topMargin: 10; bottom: parent.bottom
                  horizontalCenter: parent.horizontalCenter }
        width: parent.width - 20
        clip: true
        spacing: 10

        maximumFlickVelocity: 6000
        flickDeceleration: 1000
        highlightMoveDuration: 200
        keyNavigationEnabled: false
        currentIndex: 0

        model: roomPage.groupObj ? roomPage.groupObj.groupItems() : null

        // Pulling the list down past its top and letting go closes the page. The haptic bump is the
        // one the main screen plays when its own pull-down passes the same kind of threshold, so the
        // gesture confirms itself before the finger is lifted.
        property bool pulledEnough: false

        onContentYChanged: {
            const pulled = rows.dragging && rows.contentY < -roomPage.pullToClose;

            if (pulled && !rows.pulledEnough) {
                Haptic.play(Haptic.Bump);
            }

            rows.pulledEnough = pulled;
        }

        onDraggingChanged: {
            if (!rows.dragging && rows.pulledEnough) {
                rows.pulledEnough = false;
                roomPage.close();
            }
        }

        delegate: Loader {
            asynchronous: true
            width: rows.width

            property bool isCurrentItem: ListView.isCurrentItem

            Component.onCompleted: {
                setSource("qrc:/components/entities/Base.qml",
                          { "parentInputController": containerMain, "entityId": groupItemId,
                            "isInGroup": true, "parentGroupId": roomPage.groupId });
            }
        }
    }

    Components.ButtonNavigation {
        id: buttonNavigation

        defaultConfig: {
            "DPAD_UP": {
                "pressed": function() {
                    // stops at the first row: the page does not wrap and does not leave itself
                    if (rows.currentIndex > 0) {
                        rows.currentIndex--;
                    }
                }
            },
            "DPAD_DOWN": {
                "pressed": function() {
                    if (rows.currentIndex < rows.count - 1) {
                        rows.currentIndex++;
                    }
                }
            },
            "BACK": {
                "pressed": function() {
                    roomPage.close();
                }
            }
        }
    }
}

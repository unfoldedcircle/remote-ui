// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15

import Entity.MediaPlayer 1.0

/**
 * The physical buttons of a media player detail screen. The entity knows the command of a button and decides what the
 * press, the auto-repeats and the release of it send.
 */
QtObject {
    id: screenButtons

    // the media player of the screen, null once it is deleted
    property QtObject entityObj
    // the button configuration (overrideConfig) of the screen, with the buttons the media player has a command for:
    // BACK and HOME keep the default of the screen otherwise
    property var config: ({})

    signal playPressed()

    readonly property var buttons: ["HOME", "BACK", "RED", "GREEN", "YELLOW", "BLUE", "DPAD_UP", "DPAD_DOWN",
        "DPAD_LEFT", "DPAD_RIGHT", "DPAD_MIDDLE", "CHANNEL_UP", "CHANNEL_DOWN", "NEXT", "PREV", "VOLUME_UP",
        "VOLUME_DOWN", "MUTE", "PLAY", "POWER"]

    // the features of a media player whose screen was not open yet arrive after the screen has opened
    readonly property Connections entityConnections: Connections {
        target: screenButtons.entityObj
        ignoreUnknownSignals: true

        function onFeaturesChanged() {
            screenButtons.update();
        }
    }

    onEntityObjChanged: update()

    function update() {
        const newConfig = {};
        const entity = screenButtons.entityObj;

        if (entity) {
            buttons.forEach(function(button) {
                if (entity.screenButtonCommand(button) !== "") {
                    newConfig[button] = handlers(entity, button, false);
                }
            });

            // a button with a long press is never held
            if (entity.hasFeature(MediaPlayerFeatures.Context_menu)) {
                newConfig["DPAD_MIDDLE"] = newConfig["DPAD_MIDDLE"] ? handlers(entity, "DPAD_MIDDLE", true) : ({});
                newConfig["DPAD_MIDDLE"]["long_press"] = function() { entity.contextMenu(); };
            }
        }

        screenButtons.config = newConfig;
    }

    function handlers(entity, button, hasLongPress) {
        const showVolume = function() {
            if (button === "VOLUME_UP" || button === "VOLUME_DOWN") {
                volume.start(entity, button === "VOLUME_UP");
            }
        }

        return {
            "pressed": function() {
                // the command is read at the press: the one of POWER depends on the state
                entity.mappedButtonPressed(button, entity.screenButtonCommand(button), {}, hasLongPress);
                showVolume();
                if (button === "PLAY") {
                    screenButtons.playPressed();
                }
            },
            "pressed_repeat": function() {
                entity.mappedButtonRepeated(button);
                showVolume();
            },
            "released": function() { entity.mappedButtonReleased(button); }
        };
    }
}

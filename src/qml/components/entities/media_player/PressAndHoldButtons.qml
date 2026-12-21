// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15

import Entity.MediaPlayer 1.0

/**
 * The physical buttons of a media player detail screen for a media player with the feature `press_and_hold`: the
 * entity decides what the press, the auto-repeats and the release of a button send (a tap or a hold).
 */
QtObject {
    readonly property var buttons: ["HOME", "BACK", "RED", "GREEN", "YELLOW", "BLUE", "DPAD_UP", "DPAD_DOWN",
        "DPAD_LEFT", "DPAD_RIGHT", "DPAD_MIDDLE", "CHANNEL_UP", "CHANNEL_DOWN", "NEXT", "PREV", "VOLUME_UP",
        "VOLUME_DOWN"]

    /**
     * Replaces the handlers of the buttons that can be held. Call it after the screen has set up its own handlers:
     * a button that has a `long_press` handler by then keeps it and is never held.
     *
     * @param overrideConfig the button configuration of the screen
     * @param entityObj the media player entity
     * @param volume the volume overlay of the screen
     */
    function apply(overrideConfig, entityObj, volume) {
        if (!entityObj.hasFeature(MediaPlayerFeatures.Press_and_hold)) {
            return;
        }

        buttons.forEach(function(button) {
            const cmdId = entityObj.screenButtonCommand(button);
            if (cmdId === "") {
                return;
            }
            if (!overrideConfig[button]) {
                overrideConfig[button] = ({});
            }

            const hasLongPress = !!overrideConfig[button]["long_press"];
            const showVolume = function() {
                if (button === "VOLUME_UP" || button === "VOLUME_DOWN") {
                    volume.start(entityObj, button === "VOLUME_UP");
                }
            }

            overrideConfig[button]["pressed"] = function() {
                showVolume();
                entityObj.mappedButtonPressed(button, cmdId, {}, hasLongPress);
            }
            // a button with a long-press action doesn't auto-repeat
            if (!hasLongPress) {
                overrideConfig[button]["pressed_repeat"] = function() {
                    showVolume();
                    entityObj.mappedButtonRepeated(button, cmdId, {});
                }
            }
            overrideConfig[button]["released"] = function() {
                entityObj.mappedButtonReleased(button, cmdId, {}, hasLongPress);
            }
        });
    }
}

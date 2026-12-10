// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 COLOR WHEEL COMPONENT

 A user interface page widget that shows the color of a light on a hue and saturation wheel and sets it with a touch.
 See https://github.com/unfoldedcircle/core-api/blob/main/doc/ui-widgets.md#color-wheel

 ********************************************************************
 CONFIGURABLE PROPERTIES AND OVERRIDES:
 ********************************************************************
 - entityId: a light with the color feature
 - customText (label), showName
 - labelPosition: "top" | "bottom"
 - updateMode: "on_release" | "live"

 ColorWheel holds the configuration defaults, the geometry of the wheel and the command; ColorWheelDisc draws the
 wheel once per size. The geometry is the light detail page's: red at the top, the hue growing counter-clockwise,
 white in the centre. The wheel is always drawn at full brightness.

 The whole square around the wheel is the touch area; a touch outside the rim picks the nearest color on the rim. The
 knob jumps to the finger, and the color is sent on release, in live mode also while dragging at most every 200 ms.
 The knob shows the picked color at once and then follows the entity; without a confirmation within 3 s it shows the
 entity color again. An unavailable entity refuses the touch with a notification, like a slider. The items of a page
 take no key focus (ADR 0007).
**/

import QtQuick 2.15

import Haptic 1.0
import Entity.Controller 1.0
import ColorWheel 1.0

import "qrc:/components" as Components

Item {
    id: colorWheelWidget
    width: 240
    height: 240

    property string entityId
    property string customText
    property bool showName: false
    property string labelPosition: "top"
    property string updateMode: "on_release"

    property QtObject entityObj

    property bool supported: false
    readonly property bool live: updateMode === "live"
    readonly property bool unavailable: entityObj !== null && !entityObj.enabled
    readonly property bool unsupported: entityObj !== null && !supported
    readonly property bool marked: unavailable || unsupported
    readonly property string labelString: entityObj !== null && showName ? entityObj.name : customText
    readonly property bool labelOnTop: labelPosition !== "bottom"

    // the color and state shown: the entity's, or the picked color until the entity confirms it
    property int shownHue: 0
    property int shownSaturation: 0
    property bool shownKnown: false
    property bool shownOn: false

    property bool dragging: false
    // the touch in progress was refused: nothing is sent for it
    property bool refused: false
    property int lastSentHue: -1
    property int lastSentSaturation: -1

    // Configured entities are loaded without their features, only get_entity delivers them: they are fetched once
    // before the color feature is judged as missing.
    property bool featuresRequested: false
    property bool featuresAnswered: false

    function ensureEntityLoaded() {
        fallbackTimer.stop();
        colorWheelWidget.featuresRequested = false;
        colorWheelWidget.featuresAnswered = false;
        colorWheelWidget.entityObj = EntityController.get(entityId);
        resolveBinding();
    }

    function resolveBinding() {
        if (!entityObj) {
            colorWheelWidget.supported = false;
            syncFromEntity();
            return;
        }

        if (!entityObj.featuresLoaded() && !colorWheelWidget.featuresRequested && !colorWheelWidget.featuresAnswered) {
            colorWheelWidget.featuresRequested = true;
            EntityController.refreshEntity(entityObj.id);
        }

        const support = ColorWheel.support(entityObj);
        // as long as the features are not loaded the feature counts as present; without any it is missing
        colorWheelWidget.supported = support === ColorWheel.Supported
                || (support === ColorWheel.FeaturesUnknown && !colorWheelWidget.featuresAnswered);

        if (!colorWheelWidget.supported) {
            console.log("Color wheel widget: no light with the color feature: " + entityId);
        }

        syncFromEntity();
    }

    function syncFromEntity() {
        if (colorWheelWidget.dragging) {
            return;
        }

        fallbackTimer.stop();
        colorWheelWidget.lastSentHue = -1;
        colorWheelWidget.lastSentSaturation = -1;

        const state = ColorWheel.state(colorWheelWidget.supported ? entityObj : null);
        colorWheelWidget.shownOn = state.on;
        colorWheelWidget.shownKnown = state.known;
        colorWheelWidget.shownHue = state.hue;
        colorWheelWidget.shownSaturation = state.saturation;
    }

    // Decided once, when the touch starts: a refusal per live update would raise a notification every 200 ms.
    function commandAllowed() {
        if (!entityObj || !colorWheelWidget.supported) {
            return false;
        }

        if (EntityController.mayCommandEntity(entityObj.enabled)) {
            return true;
        }

        //: Notification when a color wheel was touched but the command was not sent because the device is unavailable. %1 is the entity name
        ui.createNotification(qsTr("%1 is unavailable").arg(entityObj.name), true);
        return false;
    }

    // a point of the touch area, relative to its top left corner
    function pickAt(x, y) {
        const picked = ColorWheel.pick(x - touchArea.width / 2, y - touchArea.height / 2, touchArea.radius);
        colorWheelWidget.shownHue = picked.hue;
        colorWheelWidget.shownSaturation = picked.saturation;
        colorWheelWidget.shownKnown = true;

        if (colorWheelWidget.live && !liveTimer.running) {
            liveTimer.start();
        }
    }

    function sendColor() {
        if (!entityObj || !colorWheelWidget.supported || colorWheelWidget.refused) {
            return;
        }

        if (colorWheelWidget.lastSentHue === colorWheelWidget.shownHue
                && colorWheelWidget.lastSentSaturation === colorWheelWidget.shownSaturation) {
            return;
        }
        colorWheelWidget.lastSentHue = colorWheelWidget.shownHue;
        colorWheelWidget.lastSentSaturation = colorWheelWidget.shownSaturation;

        const cmd = ColorWheel.command(colorWheelWidget.shownHue, colorWheelWidget.shownSaturation);
        EntityController.onEntityCommand(entityObj.id, cmd.command, cmd.params);

        // optimistic display: fall back to the entity color if the driver doesn't confirm
        fallbackTimer.restart();
    }

    function endDrag() {
        liveTimer.stop();
        const accepted = colorWheelWidget.dragging;
        colorWheelWidget.dragging = false;

        if (colorWheelWidget.refused || !accepted) {
            colorWheelWidget.refused = false;
            colorWheelWidget.syncFromEntity();
            return;
        }

        Haptic.play(Haptic.Click);
        colorWheelWidget.sendColor();
    }

    Timer {
        // live mode: send while dragging, at most every 200 ms
        id: liveTimer
        interval: 200
        repeat: true
        running: false
        onTriggered: {
            if (!colorWheelWidget.dragging) {
                liveTimer.stop();
                return;
            }
            colorWheelWidget.sendColor();
        }
    }

    Timer {
        // no confirmation from the driver: show the last known entity color again
        id: fallbackTimer
        interval: 3000
        repeat: false
        running: false
        onTriggered: colorWheelWidget.syncFromEntity()
    }

    Item {
        id: content
        anchors { fill: parent; margins: 4 }

        readonly property real labelHeight: label.visible ? label.implicitHeight : 0
        readonly property real gap: label.visible ? 6 : 0
        // the largest square beside the label; label and square are centred together
        readonly property real side: Math.max(0, Math.floor(Math.min(width, height - labelHeight - gap)))
        readonly property real groupTop: (height - labelHeight - gap - side) / 2

        Text {
            id: label
            x: 0
            y: colorWheelWidget.labelOnTop ? content.groupTop : content.groupTop + content.side + content.gap
            width: content.width
            text: colorWheelWidget.labelString
            visible: text !== ""
            maximumLineCount: 1
            elide: Text.ElideRight
            color: colors.textSecondary
            opacity: colorWheelWidget.unavailable ? ui.unavailableLabelOpacity : 1
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font: fonts.help()
        }

        MouseArea {
            // The whole square is the touch area. A touch that starts on it belongs to the wheel, not to the page
            // swipe. It stays pressable while the entity is unavailable, so the press is refused with a notification
            // like on a slider.
            id: touchArea
            x: (content.width - width) / 2
            y: colorWheelWidget.labelOnTop ? content.groupTop + content.labelHeight + content.gap : content.groupTop
            width: content.side
            height: content.side
            enabled: colorWheelWidget.supported && colorWheelWidget.entityObj !== null
            preventStealing: true

            // the knob stays inside the square: the wheel is inset by half of it
            readonly property int knobSize: width < 280 ? 36 : 48
            readonly property real radius: Math.max(0, (width - knobSize) / 2)

            onPressed: {
                colorWheelWidget.refused = !colorWheelWidget.commandAllowed();
                if (colorWheelWidget.refused) {
                    return;
                }

                colorWheelWidget.dragging = true;
                // the command switches the light on
                colorWheelWidget.shownOn = true;
                colorWheelWidget.pickAt(mouse.x, mouse.y);
            }

            onPositionChanged: {
                if (!colorWheelWidget.refused) {
                    colorWheelWidget.pickAt(mouse.x, mouse.y);
                }
            }

            onReleased: colorWheelWidget.endDrag()
            onCanceled: colorWheelWidget.endDrag()

            ColorWheelDisc {
                anchors.centerIn: parent
                width: touchArea.radius * 2
                height: width
                opacity: colorWheelWidget.unavailable ? ui.unavailableOpacity
                                                      : (colorWheelWidget.unsupported ? ui.disabledOpacity
                                                                                      : (colorWheelWidget.shownOn ? 1 : 0.35))
            }

            Rectangle {
                id: knob

                readonly property point at: ColorWheel.position(colorWheelWidget.shownHue,
                                                                colorWheelWidget.shownSaturation, touchArea.radius)

                width: touchArea.knobSize + (colorWheelWidget.dragging ? 12 : 0)
                height: width
                radius: width / 2
                x: touchArea.width / 2 + at.x - width / 2
                y: touchArea.height / 2 + at.y - height / 2
                color: ColorWheel.color(colorWheelWidget.shownHue, colorWheelWidget.shownSaturation)
                border { width: 4; color: colorWheelWidget.shownOn ? colors.textPrimary : colors.textDisabled }
                visible: colorWheelWidget.shownKnown && colorWheelWidget.entityObj !== null && !colorWheelWidget.marked
            }
        }
    }

    // the mark of an unavailable entity or a missing color feature: in the top right corner, 10 px from the edges as
    // in the web configurator, above the wheel and not dimmed with it
    Components.Icon {
        anchors { top: parent.top; topMargin: 10; right: parent.right; rightMargin: 10 }
        color: colors.red
        icon: "uc:link-slash"
        size: ui.unavailableMarkSize
        visible: colorWheelWidget.marked
    }

    Component.onCompleted: ensureEntityLoaded()
    onEntityIdChanged: ensureEntityLoaded()

    Connections {
        target: EntityController
        ignoreUnknownSignals: true

        function onEntityLoaded(success, loadedId) {
            if (!success || loadedId !== colorWheelWidget.entityId) {
                return;
            }

            // a deleted and added again entity is a new object: start over with its features
            if (EntityController.get(loadedId) !== colorWheelWidget.entityObj) {
                colorWheelWidget.ensureEntityLoaded();
                return;
            }

            colorWheelWidget.resolveBinding();
        }
    }

    Connections {
        target: colorWheelWidget.entityObj
        ignoreUnknownSignals: true

        function onColorChanged() { colorWheelWidget.syncFromEntity(); }
        function onStateChanged() {
            // a picked color waiting for its confirmation keeps its color: the state may be reported first
            if (fallbackTimer.running) {
                colorWheelWidget.shownOn = ColorWheel.state(colorWheelWidget.entityObj).on;
            } else {
                colorWheelWidget.syncFromEntity();
            }
        }
        function onEntityEnabledChanged() { colorWheelWidget.syncFromEntity(); }

        function onFeaturesChanged() {
            colorWheelWidget.featuresAnswered = true;
            colorWheelWidget.resolveBinding();
        }

        function onCommandResult(command, success) {
            // a failed color command: show the entity color again together with the error message
            if (!success && command === "light.on" && fallbackTimer.running) {
                colorWheelWidget.syncFromEntity();
            }
        }
    }
}

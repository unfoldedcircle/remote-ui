// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

/**
 TOGGLE COMPONENT

 A user interface page widget that shows a two-state entity feature as a switch and changes it with a tap.
 See https://github.com/unfoldedcircle/core-api/blob/main/doc/ui-widgets.md#toggle

 ********************************************************************
 CONFIGURABLE PROPERTIES AND OVERRIDES:
 ********************************************************************
 - entityId, feature (optional, on_off by default)
 - customText (label), showName
 - icon: shown before the label, or alone
 - labelPosition: "left" | "top"
 - narrow: the item is one cell wide, the label is always on top

 ToggleFeature holds which features are toggle-capable, when they are on and which command changes them.

 The switch is the switch of the settings screens. It shows the new state at once when the item is tapped and then
 follows the entity; it returns when the command fails or the entity does not confirm within 3 s. A tap while the
 command of the previous one is unanswered is ignored. The items of a page take no key focus (ADR 0007).
**/

import QtQuick 2.15
import QtQuick.Layouts 1.15

import Haptic 1.0
import Entity.Controller 1.0
import ToggleFeature 1.0

import "qrc:/components" as Components

Item {
    id: toggleWidget
    width: 240
    height: 120
    clip: true

    property string entityId
    property string feature: ""
    property string customText
    property string icon: ""
    property bool showName: false
    property string labelPosition: "left"
    property bool narrow: false

    property QtObject entityObj

    property bool supported: false
    readonly property bool unavailable: entityObj !== null && !entityObj.enabled
    readonly property bool unsupported: entityObj !== null && !supported
    readonly property bool marked: unavailable || unsupported
    readonly property string labelString: entityObj !== null && showName ? entityObj.name : customText
    // the mark sits in the head beside an icon or label; without them in the top right corner, so the switch stays
    // centred
    readonly property bool hasHead: labelString !== "" || icon !== ""
    readonly property bool labelOnTop: narrow || labelPosition === "top"

    // the state shown: the entity state, or the new state from a tap until the entity confirms it
    property bool shownOn: false
    // the command of a tap the core has not answered yet
    property string pendingCommand: ""

    // Configured entities are loaded without their features, only get_entity delivers them: they are fetched once
    // before a feature is judged as missing.
    property bool featuresRequested: false
    property bool featuresAnswered: false

    function ensureEntityLoaded() {
        fallbackTimer.stop();
        toggleWidget.pendingCommand = "";
        toggleWidget.featuresRequested = false;
        toggleWidget.featuresAnswered = false;
        toggleWidget.entityObj = EntityController.get(entityId);
        resolveBinding();
        syncFromEntity();
    }

    function resolveBinding() {
        if (!entityObj) {
            toggleWidget.supported = false;
            syncFromEntity();
            return;
        }

        if (!entityObj.featuresLoaded() && !toggleWidget.featuresRequested && !toggleWidget.featuresAnswered) {
            toggleWidget.featuresRequested = true;
            EntityController.refreshEntity(entityObj.id);
        }

        const support = ToggleFeature.support(entityObj, feature);
        // as long as the features are not loaded the feature counts as present; without any it is missing
        toggleWidget.supported = support === ToggleFeature.Supported
                || (support === ToggleFeature.FeaturesUnknown && !toggleWidget.featuresAnswered);

        if (!toggleWidget.supported) {
            console.log("Toggle widget: unsupported feature '" + ToggleFeature.resolve(feature)
                        + "' for entity " + entityId);
        }

        refreshShown();
    }

    // A refresh of the entity doesn't overwrite the state of an unconfirmed tap, nor the state an entity that doesn't
    // report its state keeps.
    function refreshShown() {
        if (!toggleWidget.supported
                || (!fallbackTimer.running && (entityObj === null || ToggleFeature.reportsState(entityObj)))) {
            syncFromEntity();
        }
    }

    function syncFromEntity() {
        toggleWidget.shownOn = entityObj !== null && toggleWidget.supported && ToggleFeature.isOn(entityObj, feature);
    }

    function tap() {
        if (!entityObj || !toggleWidget.supported) {
            return;
        }

        if (toggleWidget.pendingCommand !== "" || entityObj.commandInProgress) {
            return;
        }

        if (!EntityController.mayCommandEntity(entityObj.enabled)) {
            //: Notification when a toggle was tapped but the command was not sent because the device is unavailable. %1 is the entity name
            ui.createNotification(qsTr("%1 is unavailable").arg(entityObj.name), true);
            return;
        }

        const cmd = ToggleFeature.command(entityObj, feature, toggleWidget.shownOn);
        if (!cmd.command) {
            return;
        }

        Haptic.play(Haptic.Click);
        toggleWidget.pendingCommand = cmd.command;
        toggleWidget.shownOn = !toggleWidget.shownOn;
        fallbackTimer.restart();
        // a command that cannot be sent fails while it is sent: the state shown is already the new one
        EntityController.onEntityCommand(entityObj.id, cmd.command, cmd.params);
    }

    Timer {
        // no answer or no confirmation: show the entity state again and accept the next tap
        id: fallbackTimer
        interval: 3000
        repeat: false
        running: false
        onTriggered: {
            toggleWidget.pendingCommand = "";
            if (toggleWidget.entityObj && ToggleFeature.reportsState(toggleWidget.entityObj)) {
                toggleWidget.syncFromEntity();
            }
        }
    }

    Item {
        id: content
        anchors { fill: parent; leftMargin: 6; rightMargin: 6; topMargin: 3; bottomMargin: 3 }
        opacity: toggleWidget.unsupported ? ui.disabledOpacity : 1

        RowLayout {
            id: head
            visible: toggleWidget.hasHead
            spacing: 8
            // left: from the left edge to the switch; top: centred above the switch
            x: toggleWidget.labelOnTop ? Math.max(0, (content.width - width) / 2) : 6
            y: toggleWidget.labelOnTop ? Math.max(0, (content.height - height - 6 - control.height) / 2)
                                       : (content.height - height) / 2
            width: toggleWidget.labelOnTop ? Math.min(implicitWidth, content.width) : Math.max(0, control.x - 12 - x)

            Components.Icon {
                color: colors.red
                icon: "uc:link-slash"
                size: ui.unavailableMarkSize
                visible: toggleWidget.marked
            }

            Components.Icon {
                color: colors.textPrimary
                icon: toggleWidget.icon
                size: ui.sliderIconSize
                opacity: toggleWidget.unavailable ? ui.unavailableOpacity : 1
                visible: toggleWidget.icon !== ""
            }

            Text {
                Layout.fillWidth: true
                text: toggleWidget.labelString
                visible: text !== ""
                maximumLineCount: 1
                elide: Text.ElideRight
                color: colors.textSecondary
                opacity: toggleWidget.unavailable ? ui.unavailableLabelOpacity : 1
                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: toggleWidget.labelOnTop ? Text.AlignHCenter : Text.AlignLeft
                font: fonts.help()
            }
        }

        Components.Icon {
            anchors { top: parent.top; right: parent.right }
            color: colors.red
            icon: "uc:link-slash"
            size: ui.unavailableMarkSize
            visible: toggleWidget.marked && !toggleWidget.hasHead
        }

        Components.Switch {
            id: control

            // the size of a settings switch, smaller only if the item is
            readonly property real fit: Math.min(1, content.width / 90,
                                                 (toggleWidget.hasHead && toggleWidget.labelOnTop
                                                  ? content.height - head.height - 6 : content.height) / 60)

            width: 90 * fit
            height: 60 * fit
            x: toggleWidget.hasHead && !toggleWidget.labelOnTop ? content.width - width : (content.width - width) / 2
            y: toggleWidget.hasHead && toggleWidget.labelOnTop ? head.y + head.height + 6 : (content.height - height) / 2
            // not dimmed while unavailable: the dark track would vanish on black; the mark and the dimmed label
            // show the state
            checked: toggleWidget.shownOn
        }
    }

    MouseArea {
        // the whole item is the tap target, and the switch never flips itself. A drag is not a tap: a horizontal
        // one swipes the page.
        // Always enabled, so a tap never reaches the inner switch: tap() refuses what can't be sent.
        anchors.fill: parent
        onClicked: toggleWidget.tap()
    }

    Component.onCompleted: ensureEntityLoaded()
    onEntityIdChanged: ensureEntityLoaded()
    onFeatureChanged: resolveBinding()

    Connections {
        target: EntityController
        ignoreUnknownSignals: true

        function onEntityLoaded(success, loadedId) {
            if (!success || loadedId !== toggleWidget.entityId) {
                return;
            }

            // a deleted and added again entity is a new object: start over with its features
            if (EntityController.get(loadedId) !== toggleWidget.entityObj) {
                toggleWidget.ensureEntityLoaded();
                return;
            }

            toggleWidget.resolveBinding();
        }
    }

    Connections {
        target: toggleWidget.entityObj
        ignoreUnknownSignals: true

        // on_off of every type
        function onStateChanged() {
            if (ToggleFeature.resolve(toggleWidget.feature) === "on_off") {
                toggleWidget.syncFromEntity();
            }
        }
        // media player
        function onMutedChanged() {
            if (ToggleFeature.resolve(toggleWidget.feature) === "mute") {
                toggleWidget.syncFromEntity();
            }
        }
        function onShuffleChanged() {
            if (ToggleFeature.resolve(toggleWidget.feature) === "shuffle") {
                toggleWidget.syncFromEntity();
            }
        }

        function onEntityEnabledChanged() { toggleWidget.refreshShown(); }

        function onFeaturesChanged() {
            toggleWidget.featuresAnswered = true;
            toggleWidget.resolveBinding();
        }

        function onCommandResult(command, success) {
            if (command !== toggleWidget.pendingCommand) {
                return;
            }

            toggleWidget.pendingCommand = "";
            if (!success) {
                fallbackTimer.stop();
                toggleWidget.syncFromEntity();
            }
        }
    }
}

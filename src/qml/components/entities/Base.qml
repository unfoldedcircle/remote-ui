// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

import Entity.Controller 1.0
import Entity.Button 1.0
import Entity.Light 1.0
import Entity.Switch 1.0
import Entity.Climate 1.0
import Entity.Cover 1.0
import Entity.MediaPlayer 1.0
import Entity.Remote 1.0
import Entity.Activity 1.0
import Entity.Select 1.0

import Integration.Controller 1.0

import Haptic 1.0
import Config 1.0

import "qrc:/components" as Components
import "qrc:/components/entities/media_player" as MediaPlayerComponents

Rectangle {
    id: entityBaseContainer
    width: isInGroup ? ui.width - 40 : ui.width - 20; height: 130
    color: colors.black
    opacity: currentEntityObj.enabled ? 1 : 0.5
    radius: ui.cornerRadiusSmall
    border {
        color: isInGroup && !editMode ? colors.divider : colors.transparent
        width: 1
    }

    property string entityId
    property QtObject entityObjDummy: QtObject {
        property string name
        property string icon
        property string stateAsString
        property string stateInfo
        property string integrationId
        property bool enabled
        property int state
        property int type
        property string mediaImage
        property bool commandInProgress
    }
    property QtObject entityObj: entityObjDummy
    property QtObject currentEntityObj: entityObj ? entityObj : entityObjDummy

    property QtObject integrationObjDummy: QtObject {
        property string state
    }

    property QtObject integrationObj: integrationObjDummy


    property bool isHighLightEnabled: true
    property bool isSelected: isHighLightEnabled ? parent.isCurrentItem : false
    property bool isInGroup: false
    property string parentGroupId
    property bool editMode
    property bool iconOn: false
    property var controlTrigger: function() {}

    property alias button: button

    property bool hasMediaImage: currentEntityObj.type === EntityTypes.Media_player && currentEntityObj.mediaImage != ""

    function ensureEntityLoaded() {
        const e = EntityController.get(entityBaseContainer.entityId);

        if (!e) {
            entityBaseContainer.entityObj = entityBaseContainer.entityObjDummy;
            entityBaseContainer.integrationObj = entityBaseContainer.integrationObjDummy;
            entityBaseContainer.iconOn = false;
            entityBaseContainer.controlTrigger = function() {}
            button.checked = false;
            return false;
        }

        entityBaseContainer.entityObj = e;
        entityBaseContainer.integrationObj = IntegrationController.getModelItem(currentEntityObj.integrationId);
        if (!entityBaseContainer.integrationObj) {
            entityBaseContainer.integrationObj = entityBaseContainer.integrationObjDummy;
        }

        entityBaseContainer.build();
        return true;
    }

    function handleActivityOpen() {
        if (!entityBaseContainer.entityObj) {
            return false;
        }

        if (currentEntityObj.type !== EntityTypes.Activity) {
            return true;
        }

        function openActivity(showFixStates) {
            const obj = EntityController.get(entityBaseContainer.entityId);

            if (!obj) {
                return;
            }

            loadSecondContainer(EntityController.screenUrl(obj),
                                { "entityId": obj.id, "entityObj": obj, "integrationObj": integrationObj, "openFixStates": showFixStates });
        }

        // Second level of the error popup: only the recorded state is changed, no sequence runs. The same popup
        // instance is reused, its footer goes back to the first level.
        function showFixStatePopup() {
            const activityId = entityBaseContainer.entityId;

            //: Popup title when fixing the state of an activity. %1 is the activity name
            popupMenu.title = qsTr("Set the state of %1. No command is sent to the devices.").arg(currentEntityObj.name);
            popupMenu.menuItems = [
                {
                    //: Button. Mark the activity as running without sending any command
                    title: qsTr("Activity is on"),
                    icon: "uc:power-on",
                    callback: function() {
                        EntityController.setEntityState(activityId, true);
                        // the screen does not depend on the state: a refusal shows up as a notification on top of it
                        openActivity(false);
                    }
                },
                {
                    //: Button. Mark the activity as stopped without sending any command
                    title: qsTr("Activity is off"),
                    icon: "uc:power-off",
                    callback: function() { EntityController.setEntityState(activityId, false); }
                },
                {
                    //: Button. Opens the list of the activity's devices whose on/off state can be corrected
                    title: qsTr("Fix device states…"),
                    icon: "uc:list-check",
                    callback: function() { openActivity(true); }
                }
            ];
            //: Footer of a popup menu that sits one level below another one: return to it
            popupMenu.footerTitle = qsTr("Back");
            popupMenu.footerIcon = "uc:arrow-left";
            popupMenu.footerCallback = function() { showActivityPopup(); };
            popupMenu.open();
        }

        function showActivityPopup() {
            //: Popup title when an activity's start or stop sequence failed. %1 is the activity name
            popupMenu.title = qsTr("%1 failed. What do you want to do?").arg(currentEntityObj.name);
            let menuItems = [];
            menuItems.push({
                               //: Button. Imperative: start the activity.
                               title: qsTr("Turn activity on"),
                               icon: "uc:arrow-right",
                               callback: function() {
                                   checkActivityReadiness(entityBaseContainer.entityObj, true, function(activityObj) {
                                       activityObj.turnOn();
                                   });
                               }
                           });
            menuItems.push({
                               //: Button. Imperative: stop the activity.
                               title: qsTr("Turn activity off"),
                               icon: "uc:arrow-left",
                               callback: function() {
                                   checkActivityReadiness(entityBaseContainer.entityObj, false, function(activityObj) {
                                       activityObj.turnOff();
                                   });
                               }
                           });
            menuItems.push({
                               //: Button. Opens the menu to correct the recorded state of the activity or its devices
                               title: qsTr("Fix state without sending commands"),
                               icon: "uc:wrench",
                               callback: function() { showFixStatePopup(); }
                           });
            menuItems.push({
                               //: Button. Imperative: open the activity screen.
                               title: qsTr("Open activity"),
                               icon: "uc:arrow-up-right-and-arrow-down-left-from-center",
                               callback: function() { openActivity(false); }
                           });
            popupMenu.menuItems = menuItems;
            popupMenu.open();
        }


        switch (currentEntityObj.state) {
        case ActivityStates.Running:
            return true;
        case ActivityStates.Off: {
            checkActivityReadiness(entityBaseContainer.entityObj, true, function(activityObj) {
                // the state can have moved on while the check waited for the devices, or while the user
                // was deciding whether to proceed anyway
                switch (activityObj.state) {
                case ActivityStates.Off:
                    activityObj.turnOn();
                    break;
                case ActivityStates.Error:
                case ActivityStates.Timeout:
                    showActivityPopup();
                    break;
                case ActivityStates.On:
                    if (!activityObj.enabled) {
                        //: Notification when a command was not sent because the device is unavailable. %1 is the entity name
                        ui.createNotification(qsTr("%1 is unavailable").arg(activityObj.name), true);
                    } else {
                        loadSecondContainer(EntityController.screenUrl(activityObj), { "entityId": entityId, "entityObj": activityObj, "integrationObj": integrationObj });
                    }
                    break;
                }
            });
            return false;
        }
        case ActivityStates.Error:
        case ActivityStates.Timeout:
            showActivityPopup();
            return false;
        case ActivityStates.On:
            if (!currentEntityObj.enabled) {
                //: Notification when a command was not sent because the device is unavailable. %1 is the entity name
                ui.createNotification(qsTr("%1 is unavailable").arg(currentEntityObj.name), true);
                return false;
            } else {
                return true;
            }
        default:
            return true;
        }
    }

    /**
      An unavailable entity accepts no command: the tile refuses it and says so, instead of the
      press doing nothing at all. Both the tap and the keypad go through commandAllowed(), on a
      page and inside a group alike, so the refusal is always the same.

      While the remote is coming back from a wakeup every entity is marked unavailable, and the
      press still has to reach the device: EntityController.mayCommandEntity() carries that
      exception, see src/ui/entity/entityCommandPolicy.h.
      */
    function commandAllowed() {
        if (EntityController.mayCommandEntity(currentEntityObj.enabled)) {
            return true;
        }

        // an entity that could not be loaded has no name to report, the tile shows its placeholder
        if (currentEntityObj !== entityBaseContainer.entityObjDummy) {
            //: Notification when a command was not sent because the device is unavailable. %1 is the entity name
            ui.createNotification(qsTr("%1 is unavailable").arg(currentEntityObj.name), true);
        }

        return false;
    }

    function control() {
        if (!entityBaseContainer.commandAllowed()) {
            return;
        }

        entityBaseContainer.controlTrigger();
    }

    function open() {
        if (!entityObj || !entityBaseContainer.commandAllowed()) {
            return;
        }

        if (entityBaseContainer.handleActivityOpen()) {
            loadSecondContainer(EntityController.screenUrl(entityObj), { "entityId": entityId, "entityObj": entityObj, "integrationObj": integrationObj });
        }
    }

    // The icon of an entity that is off is dimmed only with the "Dim icons when off" setting; an unavailable entity's
    // icon is always dimmed.
    function iconLit(active, unavailable) {
        return !unavailable && (active || !Config.dimOffIcons);
    }

    function build() {
        switch (currentEntityObj.type) {
        case EntityTypes.Button:
            entityBaseContainer.iconOn = Qt.binding(function() {
                return iconLit(currentEntityObj.state === ButtonStates.Available || currentEntityObj.state === ButtonStates.On,
                               currentEntityObj.state === ButtonStates.Unavailable);
            });
            entityBaseContainer.controlTrigger = function() {
                if (!entityObj) {
                    return;
                }

                entityObj.push();
            }
            button.checked = false;
            break;

        case EntityTypes.Switch:
            entityBaseContainer.iconOn = Qt.binding(function() {
                return iconLit(currentEntityObj.state === SwitchStates.On, currentEntityObj.state === SwitchStates.Unavailable);
            });

            if (entityObj && entityObj.hasAnyFeature([SwitchFeatures.On_off, SwitchFeatures.Toggle])) {
                entityBaseContainer.controlTrigger = function() {
                    if (!entityObj) {
                        return;
                    }

                    entityObj.toggle();
                };
            }

            button.checked = Qt.binding(() => { return currentEntityObj.state === SwitchStates.On; });
            break;

        case EntityTypes.Climate:
            entityBaseContainer.iconOn = Qt.binding(function() {
                return iconLit(currentEntityObj.state !== ClimateStates.Off,
                               currentEntityObj.state === ClimateStates.Unavailable);
            });
            button.checked = Qt.binding(() => { return currentEntityObj.state !== ClimateStates.Off; });
            break;

        case EntityTypes.Cover:
            // an open cover is the active state, like the on/off control below: a closed one is not lit
            entityBaseContainer.iconOn = Qt.binding(function() {
                return iconLit(currentEntityObj.state === CoverStates.Open, currentEntityObj.state === CoverStates.Unavailable);
            });

            if (entityObj && entityObj.hasAllFeatures([CoverFeatures.Open, CoverFeatures.Close])) {
                entityBaseContainer.controlTrigger = function() {
                    if (!entityObj) {
                        return;
                    }

                    if (currentEntityObj.state === CoverStates.Open) {
                        entityObj.close();
                    } else if (currentEntityObj.state === CoverStates.Closed) {
                        entityObj.open();
                    }
                }
            }

            button.checked = Qt.binding(() => { return currentEntityObj.state === CoverStates.Open; });
            break;

        case EntityTypes.Light:
            entityBaseContainer.iconOn = Qt.binding(function() {
                return iconLit(currentEntityObj.state === LightStates.On, currentEntityObj.state === LightStates.Unavailable);
            });
            entityBaseContainer.controlTrigger = function() {
                if (!entityObj) {
                    return;
                }

                entityObj.toggle();
            }
            button.checked = Qt.binding(() => { return currentEntityObj.state === LightStates.On; });
            break;

        case EntityTypes.Media_player:
            entityBaseContainer.iconOn = Qt.binding(function() {
                return iconLit(currentEntityObj.state !== MediaPlayerStates.Off,
                               currentEntityObj.state === MediaPlayerStates.Unavailable);
            });
            entityBaseContainer.controlTrigger = function() {
                if (!entityObj) {
                    return;
                }

                if (currentEntityObj.state === MediaPlayerStates.Off) {
                    entityObj.turnOn();
                } else {
                    entityObj.playPause();
                }
            }
            button.checked = Qt.binding(() => { return currentEntityObj.state !== MediaPlayerStates.Off; });
            break;

        case EntityTypes.Remote:
            entityBaseContainer.iconOn = Qt.binding(function() {
                return iconLit(currentEntityObj.state === RemoteStates.On, currentEntityObj.state === RemoteStates.Unavailable);
            });
            entityBaseContainer.controlTrigger = function() {
                if (!entityObj) {
                    return;
                }

                entityObj.toggle();
            }
            button.checked = false;
            break;

        case EntityTypes.Activity:
            entityBaseContainer.iconOn = Qt.binding(function() {
                return iconLit(currentEntityObj.state !== ActivityStates.Off,
                               currentEntityObj.state === ActivityStates.Unavailable);
            });
            entityBaseContainer.controlTrigger = function() {
                entityBaseContainer.handleActivityOpen();
            }
            button.checked = Qt.binding(() => { return currentEntityObj.state === ActivityStates.On; });
            break;

        case EntityTypes.Macro:
            entityBaseContainer.iconOn = true;
            entityBaseContainer.controlTrigger = function() {
                if (!entityObj) {
                    return;
                }

                activityLoading.start(entityId, EntityTypes.Macro);
                entityObj.run();
            }
            button.checked = false;
            break;

        case EntityTypes.Sensor:
            entityBaseContainer.iconOn = true;
            button.checked = false;
            break;
        case EntityTypes.Select:
            entityBaseContainer.iconOn = true;
            entityBaseContainer.controlTrigger = function() {
                if (!entityObj) {
                    return;
                }

                entityObj.selectNext();
            }
            button.checked = false;
            break;
        case EntityTypes.Number:
            entityBaseContainer.iconOn = true;
            button.checked = false;
            break;
        case EntityTypes.Webview:
            // the icon opens the web page like the rest of the tile
            entityBaseContainer.iconOn = true;
            entityBaseContainer.controlTrigger = function() {
                entityBaseContainer.open();
            }
            button.checked = false;
            break;
        }
    }

    Behavior on opacity {
        NumberAnimation { duration: 300 }
    }

    Components.Selectable {
        id: selection
        style: "fill"
        // in the edit mode too: the fill marks the selection, the page adds the ring while a tile is held (Q-5)
        selected: entityBaseContainer.isSelected
    }

    Connections {
        target: ui
        ignoreUnknownSignals: true

        function onEditModeChanged(value) {
            editMode = value;
        }
    }

    AbstractButton {
        id: button
    }

    function openTileContextMenu() {
        if (!entityObj) {
            return;
        }

        if (ui.profile.restricted) {
            ui.createNotification(qsTr("Profile is restricted"), true);
        } else {
            root.containerMainItem.openEntityEditMenu(entityObj, entityBaseContainer.parentGroupId);
        }
    }

    Components.HapticMouseArea {
        id: mouseArea
        anchors.fill: parent
        onClicked: {
            if (!editMode) {
                entityBaseContainer.open();
            }
        }
        onPressAndHold: entityBaseContainer.openTileContextMenu()
    }

    Components.Icon {
        id: icon
        color: colors.offwhite
        icon: hasMediaImage ? "" : currentEntityObj.icon
        suffix: currentEntityObj.stateAsString
        anchors { left: parent.left; leftMargin: 10; verticalCenter: parent.verticalCenter; }
        size: 100
        visible: currentEntityObj.enabled
        opacity: entityBaseContainer.iconOn ? 1 : 0.4

        Behavior on opacity {
            NumberAnimation { duration: 300 }
        }

        Components.HapticMouseArea {
            anchors.fill: parent
            onClicked: {
                entityBaseContainer.control();
            }
            onPressAndHold: {
                if (entityObj && entityObj.type === EntityTypes.Activity && !editMode) {
                    entityBaseContainer.openTileContextMenu();
                } else {
                    mouse.accepted = false;
                }
            }
        }
    }

    MediaPlayerComponents.ImageLoader {
        id: imageClosed
        width: 100
        height: width
        anchors.centerIn: icon
        opacity: visible ? 1 : 0
        enabled: visible
        visible: hasMediaImage && currentEntityObj.enabled
        url: hasMediaImage ? currentEntityObj.mediaImage : ""
        aspectFit: true
        alignCentered: true

        Behavior on opacity {
            NumberAnimation { duration: 300 }
        }
    }

    Components.Icon {
        color: colors.offwhite
        icon: "uc:ban"
        anchors.centerIn: icon
        size: 100
        visible: !editMode && !currentEntityObj.enabled
    }

    // dark disc behind the spinner so it stays legible over album art
    Rectangle {
        width: 56; height: 56
        radius: width / 2
        color: colors.black
        opacity: 0.2
        anchors.centerIn: icon
        visible: commandLoadingIndicator.visible
    }

    Image {
        id: commandLoadingIndicator
        width: 44; height: 44
        anchors.centerIn: icon
        source: "qrc:/images/loader_small.png"
        fillMode: Image.PreserveAspectFit
        visible: !editMode && currentEntityObj.commandInProgress

        RotationAnimation on rotation {
            running: commandLoadingIndicator.visible
            loops: Animation.Infinite
            from: 0; to: 360
            duration: 1200
        }
    }

    ColumnLayout {
        id: titleContainer

        spacing: 0
        anchors { left: icon.right; leftMargin: 20; right: parent.right; rightMargin: editMode ? 100 : 20; verticalCenter: parent.verticalCenter; }

        Text {
            id: titleText

            Layout.fillWidth: true
            text: currentEntityObj.name
            verticalAlignment: Text.AlignVCenter
            wrapMode: Text.WrapAtWordBoundaryOrAnywhere
            maximumLineCount: 2
            elide: Text.ElideRight
            color: colors.offwhite
            font: fonts.primaryFont(30)
            lineHeight: 0.8
        }

        RowLayout {
            spacing: 4

            Components.Icon {
                color: colors.red
                icon: "uc:link-slash"
                size: 40
                // the integration objects are dropped and loaded again after a reconnect: null in between
                visible: integrationObj ? integrationObj.state != "connected" && integrationObj.state != "" : false
            }

            Text {
                id: statusText

                Layout.fillWidth: true
                text: currentEntityObj.stateInfo
                maximumLineCount: 1
                elide: Text.ElideRight
                // on the selection fill everything is drawn in the primary text colour
                color: selection.shown ? colors.textPrimary : colors.textSecondary
                verticalAlignment: Text.AlignVCenter
                font: fonts.help()
                visible: currentEntityObj.stateInfo !== ""
            }
        }
    }

    Components.PopupMenu {
        id: popupMenu
        parent: root
    }

    Component.onCompleted: ensureEntityLoaded()
    onEntityIdChanged: ensureEntityLoaded()

    Connections {
        target: IntegrationController
        ignoreUnknownSignals: true

        function onIntegrationsLoaded() {
            entityBaseContainer.integrationObj = IntegrationController.getModelItem(currentEntityObj.integrationId);
            if (!entityBaseContainer.integrationObj) {
                entityBaseContainer.integrationObj = entityBaseContainer.integrationObjDummy;
            }
        }
    }

    Connections {
        target: EntityController
        ignoreUnknownSignals: true
        enabled: !entityBaseContainer.entityObj || entityBaseContainer.entityObj === entityBaseContainer.entityObjDummy

        function onEntityLoaded(success, loadedId) {
            if (!success || loadedId !== entityBaseContainer.entityId) {
                return;
            }

            entityBaseContainer.ensureEntityLoaded();
        }
    }
}

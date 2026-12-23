// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtGraphicalEffects 1.0
import QtQml.Models 2.1

import Entity.Controller 1.0
import Entity.Activity 1.0
import Entity.MediaPlayer 1.0
import Group.Controller 1.0
import Haptic 1.0

import Config 1.0
import HwInfo 1.0

import "qrc:/components" as Components
import "qrc:/components/entities" as EntityComponents
import "qrc:/components/entities/media_player" as MediaPlayerComponents

Item {
    id: mainContainerRoot
    width: parent.width; height: parent.height
    clip: true
    enabled: state === "visible" ? true : false
    
    Component.onCompleted: {
        buttonNavigation.takeControl();
        ui.inputController.setBaseOwner(mainContainerRoot);
    }

    property alias statusBar: statusBar
    property alias pages: pages
    property alias currentPage: pages.currentItem
    property QtObject currentEntity: pages.currentItem.currentItem

    property QtObject entityObjToEdit
    property QtObject groupObjToEdit

    property int menuShift: 150
    property double menuFade: 0

    // The page menu (HOME long press). It is also the keypad's way to the page selector and the profile
    // page, which are otherwise opened by touch. A restricted profile gets the entries that change
    // nothing: the page selector, the profile page and the tips.
    function openPageEditMenu() {
        popupMenu.title = pages.currentItem.title;
        let menuItems = [];
        const restricted = ui.profile.restricted;

        if (!restricted) {
            menuItems.push({
                               title: qsTr("Add entity"),
                               icon: "uc:plus",
                               callback: function() {
                                   loadSecondContainer("qrc:/components/entities/EntityAdd.qml", { "pageId": currentPage._id });
                               }
                           });

            menuItems.push({
                               title: qsTr("Add group"),
                               icon: "uc:plus",
                               callback: function() {
                                   loadSecondContainer("qrc:/components/group/GroupAdd.qml", { "pageId": currentPage._id });
                               }
                           });
        }

        // the page selector (tapping the page title) has no key of its own
        menuItems.push({
                           //: Menu entry that opens the page selector
                           title: qsTr("Pages"),
                           icon: "uc:list",
                           callback: function() {
                               loadSecondContainer("qrc:/components/PageSelector.qml", { currentPage: pages.currentItem.title });
                           }
                       });

        if (!restricted) {
            menuItems.push({
                               title: qsTr("Reorder"),
                               icon: "uc:bars",
                               callback: function() {
                                   if (currentPage.count > 0) {
                                       ui.editMode = true;
                                   } else {
                                       ui.createActionableNotification(qsTr("Page is empty"), qsTr("There is nothing to reorder. Try adding entities or groups first."))
                                   }
                               }
                           });

            // the selected tile's own menu (rename, icon, remove; edit entities, delete for a group)
            // is reached from here with the keypad: the tile's long press is taken by open / toggle
            const tile = currentEntity ? currentEntity.delegateItem : null;
            if (tile && tile.groupObj) {
                const groupObj = tile.groupObj;
                menuItems.push({
                                   //: Menu entry that opens the edit menu of the selected group or entity, %1 is its name
                                   title: qsTr("Edit %1").arg(groupObj.groupName()),
                                   icon: "uc:pen-to-square",
                                   callback: function() {
                                       openGroupEditMenu(groupObj);
                                   }
                               });
            } else if (tile && tile.entityObj) {
                const entityObj = tile.entityObj;
                menuItems.push({
                                   title: qsTr("Edit %1").arg(entityObj.name),
                                   icon: "uc:pen-to-square",
                                   callback: function() {
                                       openEntityEditMenu(entityObj, "");
                                   }
                               });
            }
        }

        // the profile page (the profile icon in the status bar, or the pull-down menu) has no key of its
        // own either: it leads to the profile list, the web configurator and the settings
        menuItems.push({
                           title: restricted
                                  //: Page menu entry of a restricted profile: opens the profile page (profile list and About)
                                  ? qsTr("Profile")
                                  //: Page menu entry: opens the profile page with the profile list, the web configurator and the settings
                                  : qsTr("Profile & settings"),
                           icon: "uc:user",
                           callback: function() {
                               loadSecondContainer("qrc:/components/Profile.qml");
                           }
                       });

        menuItems.push({
                           title: qsTr("Show tips"),
                           icon: "uc:circle-info",
                           callback: function() {
                               ui.showHelp = true;
                           }
                       });

        popupMenu.menuItems = menuItems;
        popupMenu.open();
    }

    // Use the same state correction request as the activity screen, never a sequence command.
    function correctableActivity(entityId) {
        const activity = EntityController.get(entityId);
        if (!activity || activity.type !== EntityTypes.Activity || ui.profile.restricted) {
            return null;
        }
        if (activity.state === ActivityStates.Unavailable) {
            ui.createNotification(qsTranslate("Activity", "%1 is unavailable, its state cannot be changed").arg(activity.name), true);
            return null;
        }
        if (activity.state === ActivityStates.Running) {
            ui.createNotification(qsTranslate("Activity", "%1 is running, its state cannot be changed").arg(activity.name), true);
            return null;
        }
        return activity;
    }

    function showActivityStateCorrection(entityId) {
        const activity = correctableActivity(entityId);
        if (!activity) {
            return;
        }

        popupMenu.title = qsTranslate("Activity", "Fix states");
        popupMenu.detail = qsTranslate("Activity", "State: %1").arg(activity.stateAsString)
                + "\n" + qsTranslate("Activity", "Set the state of %1. No command is sent to the devices.").arg(activity.name);
        popupMenu.menuItems = [
            {
                title: qsTranslate("Activity", "Activity is off"),
                icon: "uc:power-off",
                callback: function() {
                    if (correctableActivity(entityId)) {
                        EntityController.setEntityState(entityId, false);
                    }
                }
            },
            {
                title: qsTranslate("Activity", "Activity is on"),
                icon: "uc:power-on",
                callback: function() {
                    if (correctableActivity(entityId)) {
                        EntityController.setEntityState(entityId, true);
                    }
                }
            }
        ];
        popupMenu.footerTitle = qsTranslate("ActionableNotification", "Cancel");
        popupMenu.open();
    }

    function openEntityEditMenu(obj, parentGroupId) {
        mainContainerRoot.entityObjToEdit = obj;

        popupMenu.title = obj.name;
        let menuItems = [];

        if (obj.type === EntityTypes.Activity) {
            const activityId = obj.id;
            menuItems.push({
                               title: qsTranslate("Activity", "Fix states"),
                               icon: "uc:wrench",
                               callback: function() { showActivityStateCorrection(activityId); }
                           });
        }

        menuItems.push({
                           title: qsTr("Rename"),
                           icon: "uc:pen-to-square",
                           callback: function() {
                               loadSecondContainer("qrc:/components/entities/EntityRename.qml", { "entityId": obj.id, "entityName": obj.name });
                           }
                       });

        menuItems.push({
                           title: qsTr("Change icon"),
                           icon: obj.icon,
                           callback: function() {
                               iconSelector.open();
                               entityIconChange.enabled = true;
                           }
                       });

        menuItems.push({
                           title: qsTr("Remove"),
                           icon: "uc:trash",
                           callback: function() {
                               if (parentGroupId !== "") {
                                   let group = GroupController.get(parentGroupId);
                                   group.removeEntity(obj.id);
                               } else {
                                   currentPage.items.removeItem(obj.id);
                               }
                               currentPage.items.removeItem(obj.id);
                               ui.updatePageItems(currentPage._id);
                           }
                       });

        popupMenu.menuItems = menuItems;
        popupMenu.open();
    }

    function openGroupEditMenu(obj) {
        mainContainerRoot.groupObjToEdit = obj;

        popupMenu.title = obj.groupName();
        let menuItems = [];

        menuItems.push({
                           title: qsTr("Rename"),
                           icon: "uc:pen-to-square",
                           callback: function() {
                               loadSecondContainer("qrc:/components/group/GroupRename.qml", { "groupId": obj.groupId(), "groupName": obj.groupName() });
                           }
                       });

        menuItems.push({
                           title: qsTr("Edit entities"),
                           icon: "uc:list",
                           callback: function() {
                               loadSecondContainer("qrc:/components/group/GroupEdit.qml", { "groupId": obj.groupId(), "groupName": obj.groupName(), "groupData": obj });
                           }
                       });

        menuItems.push({
                           title: qsTr("Delete"),
                           icon: "uc:trash",
                           callback: function() {
                               GroupController.deleteGroup(obj.groupId());
                               currentPage.items.removeItem(obj.groupId());
                               ui.updatePageItems(currentPage._id);
                           }
                       });

        popupMenu.menuItems = menuItems;
        popupMenu.open();
    }

    function closeMenu() {
        pages.anchors.topMargin = 0;
        pages.opacity = 1;
        statusBar.opacity = 1;
        mainContainerRoot.menuFade = 0;
        mainContainerBlockingMouseArea.enabled = false;
    }

    state: "visible"
    
    transform: Scale {
        origin.x: mainContainerRoot.width/2; origin.y: mainContainerRoot.height/2
    }
    
    states: [
        State {
            name: "hidden"
            PropertyChanges { target: mainContainerRoot; y: -140; scale: 0.6; opacity: 0 }
        },
        State {
            name: "visible"
            PropertyChanges { target: mainContainerRoot; scale: 1; opacity: 1 }
        }
    ]
    transitions: [
        Transition {
            to: "hidden"
            
            ParallelAnimation {
                PropertyAnimation { target: mainContainerRoot; properties: "y, scale, opacity"; easing.type: Easing.OutExpo; duration: 300 }
            }
        },
        Transition {to: "visible";
            SequentialAnimation {
                PauseAnimation { duration: 200 }
                ParallelAnimation {
                    PropertyAnimation { target: mainContainerRoot; properties: "y, scale, opacity"; easing.type: Easing.OutExpo; duration: 300 }
                }
            }
        }
    ]

//    onStateChanged: {
//        if (mainContainerRoot.state === "visible") {
//            buttonNavigation.takeControl();
//        }
//    }
    
    // The main screen is hidden while an entity screen covers it (entities/BaseDetail.qml). When it owns the input with
    // nothing open on top of it, it must be shown: hidden, it is a black screen, disabled for touches, that no key
    // leaves. Whatever left it hidden, it is shown here, with a warning that names the state for the log.
    function showWhenUncovered() {
        if (ui.inputController.activeItem !== mainContainerRoot) {
            return;
        }

        const covered = containerSecond.loader.active || containerThird.loaderThird.active;
        console.info("Main screen owns the input: state", mainContainerRoot.state, "opacity", mainContainerRoot.opacity,
                     covered ? "- a screen is open on top" : "");

        if (mainContainerRoot.state !== "visible" && !covered) {
            console.warn("Main screen hidden with nothing open on top of it: showing it");
            mainContainerRoot.state = "visible";
        }
    }

    Connections {
        target: ui.inputController
        ignoreUnknownSignals: true

        // deferred: the input comes back while the screen on top is still being destroyed
        function onActiveItemChanged() {
            Qt.callLater(mainContainerRoot.showWhenUncovered);
        }
    }

    // Edit mode (reorder, entered from the page menu): DPAD_MIDDLE picks the selected tile up
    // and drops it, UP / DOWN move a picked-up tile, LEFT / RIGHT are ignored (a page change ends
    // the edit mode), BACK leaves the edit mode and saves the order.
    readonly property bool reordering: ui.editMode && pages.currentItem && pages.currentItem.heldIndex >= 0

    Components.ButtonNavigation {
        id: buttonNavigation
        defaultConfig: {
            "DPAD_RIGHT": {
                "pressed": function() {
                    if (mainContainerBlockingMouseArea.enabled) {
                        mainContainerRoot.closeMenu();
                        return;
                    }

                    if (ui.editMode) {
                        return;
                    }

                    pages.incrementCurrentIndex();
                }
            },
            "DPAD_LEFT": {
                "pressed": function() {
                    if (mainContainerBlockingMouseArea.enabled) {
                        mainContainerRoot.closeMenu();
                        return;
                    }

                    if (ui.editMode) {
                        return;
                    }

                    pages.decrementCurrentIndex();
                }
            },
            "BACK": {
                "pressed": function() {
                    if (ui.editMode) {
                        ui.editMode = false;
                    }
                }
            },
            // page navigation
            "DPAD_DOWN": {
                "pressed": function() {
                    if (mainContainerBlockingMouseArea.enabled) {
                        mainContainerRoot.closeMenu();
                        return;
                    }

                    if (mainContainerRoot.reordering) {
                        pages.currentItem.moveHeld(1);
                        return;
                    }

                    if (!currentEntity.delegateItem.groupObj) {
                        pages.currentItem.incrementCurrentIndex();
                    } else if (currentEntity.delegateItem.groups.currentIndex === currentEntity.delegateItem.groups.count - 1 || currentEntity.delegateItem.state === "closed") {
                        pages.currentItem.incrementCurrentIndex();
                    } else {
                        currentEntity.delegateItem.groups.incrementCurrentIndex();
                    }
                }
            },
            "DPAD_UP": {
                "pressed": function() {
                    if (mainContainerBlockingMouseArea.enabled) {
                        mainContainerRoot.closeMenu();
                        return;
                    }

                    if (mainContainerRoot.reordering) {
                        pages.currentItem.moveHeld(-1);
                        return;
                    }

                    if (!currentEntity.delegateItem.groupObj) {
                        pages.currentItem.decrementCurrentIndex();
                    }  else if (currentEntity.delegateItem.groups.currentIndex === 0 || currentEntity.delegateItem.state === "closed") {
                        pages.currentItem.decrementCurrentIndex();
                    } else {
                        currentEntity.delegateItem.groups.decrementCurrentIndex();
                    }
                }
            },
            "DPAD_MIDDLE": {
                "pressed": function() {
                    if (mainContainerBlockingMouseArea.enabled) {
                        mainContainerRoot.closeMenu();
                        return;
                    }

                    if (ui.editMode) {
                        pages.currentItem.toggleHeld();
                        return;
                    }

                    if (!currentEntity.delegateItem.groupObj) {
                        if (Config.entityButtonFuncInverted) {
                            currentEntity.delegateItem.open();
                        } else {
                            currentEntity.delegateItem.control();
                        }
                    } else {
                        if (currentEntity.delegateItem.state === "closed") {
                            if (Config.entityButtonFuncInverted) {
                                currentEntity.delegateItem.open();
                            } else {
                                currentEntity.delegateItem.toggle();
                            }
                        } else {
                            // open() and control() refuse an unavailable entity themselves, on a
                            // page and inside a group alike
                            if (Config.entityButtonFuncInverted) {
                                currentEntity.delegateItem.groups.currentItem.item.open();
                            } else {
                                currentEntity.delegateItem.groups.currentItem.item.control();
                            }
                        }
                    }
                },
                "long_press": function() {
                    if (mainContainerBlockingMouseArea.enabled) {
                        mainContainerRoot.closeMenu();
                        return;
                    }

                    if (ui.editMode) {
                        return;
                    }

                    if (!currentEntity.delegateItem.groupObj) {
                        if (Config.entityButtonFuncInverted) {
                            currentEntity.delegateItem.control();
                        } else {
                            currentEntity.delegateItem.open();
                        }
                    } else {
                        if (currentEntity.delegateItem.state === "closed") {
                            if (Config.entityButtonFuncInverted) {
                                currentEntity.delegateItem.toggle();
                            } else {
                                currentEntity.delegateItem.open();
                            }
                        } else {
                            if (Config.entityButtonFuncInverted) {
                                currentEntity.delegateItem.groups.currentItem.item.control();
                            } else {
                                currentEntity.delegateItem.groups.currentItem.item.open();
                            }
                        }
                    }
                }
            },
            "CHANNEL_UP": {
                "pressed": function() {
                    if (ui.editMode) {
                        return;
                    }

                    if (mainContainerBlockingMouseArea.enabled) {
                        mainContainerRoot.closeMenu();
                        return;
                    }

                    if (currentEntity.delegateItem.groupObj) {
                        if (currentEntity.delegateItem.state === "open") {
                            currentEntity.delegateItem.close();
                        }
                    }
                }
            },
            "CHANNEL_DOWN": {
                "pressed": function() {
                    if (ui.editMode) {
                        return;
                    }

                    if (mainContainerBlockingMouseArea.enabled) {
                        mainContainerRoot.closeMenu();
                        return;
                    }

                    if (currentEntity.delegateItem.groupObj) {
                        if (currentEntity.delegateItem.state === "closed") {
                            currentEntity.delegateItem.open();
                        }
                    }
                }
            },
            "HOME": {
                "pressed": function() {
                    mainContainerRoot.showWhenUncovered();

                    if (mainContainerBlockingMouseArea.enabled) {
                        mainContainerRoot.closeMenu();
                        return;
                    }

                    if (ui.editMode) {
                        ui.editMode = false;
                    }
                    pages.currentItem.currentIndex = 0;
                    pages.currentItem.positionViewAtBeginning();
                },
                "long_press": function() {
                    if (mainContainerBlockingMouseArea.enabled) {
                        mainContainerRoot.closeMenu();
                        return;
                    }

                    openPageEditMenu();
                }
            }
        }
    }

    Components.IconSelector {
        id: iconSelector

        Connections {
            id: entityIconChange
            target: iconSelector
            ignoreUnknownSignals: true
            enabled: false

            function onIconSelected(icon) {
                entityIconChange.enabled = false;
                EntityController.setEntityIcon(mainContainerRoot.entityObjToEdit.id, icon);
            }
        }
    }

    DelegateModel {
        id: visualModel

        model: ui.pages
        delegate: Components.Page { width: PathView.view.width; height: PathView.view.height; anchors.top: parent.top }
    }

    Item {
        id: mainMenu
        width: parent.width
        height: 150
        opacity: mainContainerRoot.menuFade * 2

        RowLayout {
            anchors.fill: parent
            anchors.topMargin: 35
            anchors.bottomMargin: 35

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 80

                Components.HapticMouseArea {
                    width: 80
                    height: 80
                    anchors.centerIn: parent

                    Rectangle {
                        width: parent.width; height: parent.height
                        radius: width / 2
                        color: colors.offwhite
                        opacity: 0.1
                        anchors.centerIn: parent
                    }

                    Components.Icon {
                        Layout.alignment: Qt.AlignVCenter

                        color: colors.offwhite
                        icon: ui.profile.icon
                        size: 80
                    }

                    onClicked: {
                        mainContainerRoot.closeMenu();
                        loadSecondContainer("qrc:/components/ProfileSwitch.qml");
                    }
                }
            }

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 80
                visible: !ui.profile.restricted

                Components.HapticMouseArea {
                    width: 80
                    height: 80
                    anchors.centerIn: parent

                    Rectangle {
                        width: parent.width; height: parent.height
                        radius: width / 2
                        color: colors.offwhite
                        opacity: 0.1
                        anchors.centerIn: parent
                    }

                    Components.Icon {
                        Layout.alignment: Qt.AlignVCenter

                        color: colors.offwhite
                        icon: "uc:globe-pointer"
                        size: 80
                    }

                    onClicked: {
                        mainContainerRoot.closeMenu();
                        loadSecondContainer("qrc:/components/WebConfig.qml");
                    }
                }
            }

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 80
                visible: !ui.profile.restricted

                Components.HapticMouseArea {
                    width: 80
                    height: 80
                    anchors.centerIn: parent

                    Rectangle {
                        width: parent.width; height: parent.height
                        radius: width / 2
                        color: colors.offwhite
                        opacity: 0.1
                        anchors.centerIn: parent
                    }

                    Components.Icon {
                        Layout.alignment: Qt.AlignVCenter

                        color: colors.offwhite
                        icon: "uc:gear"
                        size: 80
                    }

                    onClicked: {
                        mainContainerRoot.closeMenu();
                        loadSecondContainer("qrc:/components/SettingsNew.qml");
                    }
                }
            }
        }
    }

    PathView {
        id: pages
        width: parent.width; height: parent.height
        anchors { top: parent.top; horizontalCenter: parent.horizontalCenter }
        interactive: pages.count > 1

        snapMode: PathView.SnapToItem
        highlightRangeMode: PathView.StrictlyEnforceRange
        highlightMoveDuration: 200

        maximumFlickVelocity: 6000
        flickDeceleration: 1000

        model: visualModel
        cacheItemCount: 5

        path: Path {
            startX: -pages.width / 2 * (pages.count - 1)
            startY: pages.height / 2

            PathLine { x: -(pages.width / 2 * (pages.count - 1)) + (pages.width * pages.count); y: pages.height / 2 }
        }

        preferredHighlightEnd: 0.5
        preferredHighlightBegin: 0.5

        Behavior on anchors.topMargin {
            NumberAnimation { easing.type: Easing.OutExpo; duration: 500 }
        }

        Behavior on opacity {
            NumberAnimation { easing.type: Easing.OutExpo; duration: 500 }
        }
    }

    Connections {
        target: pages.currentItem
        ignoreUnknownSignals: true

        function onDraggedDownYChanged(contentY, treshold) {
            if ((contentY < -treshold + 100) && !mainContainerBlockingMouseArea.enabled) {
                // start fading
                mainContainerRoot.menuFade = (100 - (Math.abs(treshold) - Math.abs(contentY))) / 200;
                pages.anchors.topMargin = 100 - (Math.abs(treshold) - Math.abs(contentY));
                pages.opacity = 1 - mainContainerRoot.menuFade;
                statusBar.opacity = 1 - mainContainerRoot.menuFade * 2;
            }

            if ((contentY < -treshold) && !mainContainerBlockingMouseArea.enabled) {
                Haptic.play(Haptic.Bump);
                pages.anchors.topMargin = mainContainerRoot.menuShift;
                mainContainerBlockingMouseArea.enabled = true;
                pages.opacity = 0.5;
                statusBar.opacity = 0;
            }

        }
    }

    // bottom gradient
    Item {
        width: parent.width; height: 60
        anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter }
        opacity: pages.currentItem && pages.currentItem.atYEnd ? 0 : 1

        Behavior on opacity { PropertyAnimation { duration: 300; easing.type: Easing.OutExpo } }

        LinearGradient {
            anchors.fill: parent
            start: Qt.point(0, 0)
            end: Qt.point(0, 50)
            gradient: Gradient {
                GradientStop { position: 0.0; color: colors.transparent }
                GradientStop { position: 1.0; color: colors.black }
            }
        }
    }

    Components.StatusBar {
        id: statusBar
        anchors { top: parent.top; horizontalCenter: parent.horizontalCenter }
    }

    Components.PopupMenu {
        id: popupMenu
    }

    Loader {
        anchors.fill: parent
        active: ui.showHelp
        // above the status bar
        z: 10
        asynchronous: true
        source: "qrc:/components/help-overlay/Main.qml"
    }

    MouseArea {
        id: mainContainerBlockingMouseArea
        anchors.fill: pages
        enabled: false

        onClicked: mainContainerRoot.closeMenu()
    }
}

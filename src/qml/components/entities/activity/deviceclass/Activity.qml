// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.Controls 2.15

import Haptic 1.0
import Entity.Activity 1.0
import Entity.MediaPlayer 1.0
import Entity.Controller 1.0
import Config 1.0
import ColorWheel 1.0
import Power 1.0
import Power.Modes 1.0

import "qrc:/components" as Components
import "qrc:/components/entities" as EntityComponents

EntityComponents.BaseDetail {
    id: activityBase

    property var pages: entityObj.ui.pages
    property var defaultBackground: entityObj.ui.background
    property QtObject mediaWidgetEntityObj
    // the activity's web view widget has been created (at most one per activity)
    property bool webViewWidgetCreated: false
    property bool resumeWindow: false
    property bool powerOffPressed: false
    // open the menu on the "Fix states" page once the screen is up, set by the error popup of the activity tile
    property bool openFixStates: false

    // Keypad selection in the activity menu (button navigation driven, see docs/key-navigation.md idiom b):
    // 0 is the button at the top of the current menu page ("Fix states" / "Back"), 1..n the list items below it.
    // The menu's ButtonNavigation owns the input while the menu is open, the popup on top of it takes over
    // while it is shown, so exactly one layer reacts to a key.
    property int menuSelected: 0

    function menuList() {
        return extraContent.currentIndex === 0 ? includedEntitiesList : fixedEntitiesList;
    }

    function showMenuPage(index) {
        extraContent.currentIndex = index;
        activityBase.menuSelected = 0;
    }

    function openMenu() {
        showMenuPage(0);
        activityMenu.open();
    }

    function closeMenu() {
        activityMenu.close();
        // reset the page once the menu has slid out of view
        ui.setTimeOut(400, () => { showMenuPage(0); });
    }

    function menuMoveSelection(delta) {
        const list = menuList();
        const next = Math.max(0, Math.min(list.count, activityBase.menuSelected + delta));
        activityBase.menuSelected = next;
        if (next > 0) {
            list.currentIndex = next - 1;
        }
    }

    function menuActivateSelection() {
        if (activityBase.menuSelected === 0) {
            showMenuPage(extraContent.currentIndex === 0 ? 1 : 0);
            return;
        }

        const item = menuList().currentItem;
        if (item) {
            item.activate();
        }
    }

    function setupMenuNavigation() {
        activityMenu.buttonNavigation.extendDefaultConfig({
            "DPAD_UP": {
                "pressed": function() { menuMoveSelection(-1); }
            },
            "DPAD_DOWN": {
                "pressed": function() { menuMoveSelection(1); }
            },
            "DPAD_MIDDLE": {
                "pressed": function() { menuActivateSelection(); }
            },
            "BACK": {
                "pressed": function() {
                    // the fix states page goes back to the menu, the menu closes
                    if (extraContent.currentIndex > 0) {
                        showMenuPage(0);
                    } else {
                        closeMenu();
                    }
                }
            }
        });
    }

    function triggerCommand(entityId, cmdId, params) {
        let e = EntityController.get(entityId);

        if (e.type === EntityTypes.Macro) {
            activityLoading.start(entityId, EntityTypes.Macro);
        }

        EntityController.onEntityCommand(
                    entityId,
                    cmdId,
                    (params ? params : {}))

        if (e.type === EntityTypes.Activity && cmdId === "activity.start") {
            loadActivityToSecondContainer(e);
            activityBase.close();
        }
    }

    function parsePageItems(page, index, container) {
        const items = page.items
        const gridWidth = page.grid ? page.grid.width : 4;
        const gridHeight = page.grid ? page.grid.height : 6;
        const gridSizeW = uiPages.width / gridWidth
        const gridSizeH = uiPages.height / gridHeight

        items.forEach(function(item, itemIndex) {
            switch (item.type) {
            case "text":
            case "icon":
                // held, an item of a remote or a media player repeats its command; items of other entities only tap
                const target = item.command && item.command.entity_id ? EntityController.get(item.command.entity_id) : null;
                const holdEntity = target && (target.type === EntityTypes.Remote || target.type === EntityTypes.Media_player) ? target : null;
                if (holdEntity) {
                    EntityController.loadFeatures(item.command.entity_id);
                }

                let component = Qt.createComponent("qrc:/components/ButtonIcon.qml");
                component.createObject(container, {
                                           "holdEntity": holdEntity,
                                           "holdId": "touch:" + entityObj.id + ":" + index + ":" + itemIndex,
                                           "holdCmdId": holdEntity ? String(item.command.cmd_id) : "",
                                           "holdParams": holdEntity && item.command.params ? item.command.params : {},
                                           "markEntityId": item.command && item.command.entity_id ? item.command.entity_id : "",
                                           "x": gridSizeW * item.location.x,
                                           "y": gridSizeH * item.location.y,
                                           "width": gridSizeW * (item.size ? (item.size.width ? item.size.width : 1) : 1),
                                           "height": gridSizeH * (item.size ? (item.size.height ? item.size.height : 1) : 1),
                                           "icon": item.icon ? item.icon : "",
                                           "text": item.text ? item.text : "",
                                           "trigger": function() {
                                               if (item.command.entity_id) {
                                                   activityBase.triggerCommand(item.command.entity_id, item.command.cmd_id, item.command.params);
                                               }
                                           }
                                       });

                break;
            case "media_player":
                let mediaComponent = Qt.createComponent("qrc:/components/entities/activity/MediaComponent.qml");
                mediaComponent.createObject(container, {
                                                "x": gridSizeW * item.location.x,
                                                "y": gridSizeH * item.location.y,
                                                "width": gridSizeW * (item.size ? (item.size.width ? item.size.width : 1) : 1),
                                                "height": gridSizeH * (item.size ? (item.size.height ? item.size.height : 1) : 1),
                                                "entityId": item.media_player_id,
                                                // shown unless the widget's settings turn them off
                                                "showControls": !(item.media_player && item.media_player.show_controls === false),
                                                "gridWidth": gridWidth,
                                                "gridHeight": gridHeight,
                                                "aspectFit": !Config.fillMediaArtwork
                                            });
                activityBase.mediaWidgetEntityObj = EntityController.get(item.media_player_id);
                break;
            case "sensor":
                let sensorComponent = Qt.createComponent("qrc:/components/SensorWidget.qml");
                sensorComponent.createObject(container, {
                                                 "x": gridSizeW * item.location.x,
                                                 "y": gridSizeH * item.location.y,
                                                 "width": gridSizeW * (item.size ? (item.size.width ? item.size.width : 1) : 1),
                                                 "height": gridSizeH * (item.size ? (item.size.height ? item.size.height : 1) : 1),
                                                 "entityId": item.sensor.sensor_id,
                                                 "customText": item.text ? item.text : "",
                                                 "showLabel": item.sensor.show_label,
                                                 "showUnit": item.sensor.show_unit
                                             });
                break;
            case "select":
                let selectComponent = Qt.createComponent("qrc:/components/SelectWidget.qml");
                selectComponent.createObject(container, {
                                                 "x": gridSizeW * item.location.x,
                                                 "y": gridSizeH * item.location.y,
                                                 "width": gridSizeW * (item.size ? (item.size.width ? item.size.width : 1) : 1),
                                                 "height": gridSizeH * (item.size ? (item.size.height ? item.size.height : 1) : 1),
                                                 "entityId": item.select.select_id,
                                                 "customText": item.text ? item.text : "",
                                                 "showName": item.select.show_name ? item.select.show_name : false
                                             });
                break;
            case "slider":
                let sliderComponent = Qt.createComponent("qrc:/components/SliderWidget.qml");
                sliderComponent.createObject(container, {
                                                 "x": gridSizeW * item.location.x,
                                                 "y": gridSizeH * item.location.y,
                                                 "width": gridSizeW * (item.size ? (item.size.width ? item.size.width : 1) : 1),
                                                 "height": gridSizeH * (item.size ? (item.size.height ? item.size.height : 1) : 1),
                                                 // the orientation follows the size in cells, not in pixels
                                                 "vertical": (item.size && item.size.height ? item.size.height : 1)
                                                             > (item.size && item.size.width ? item.size.width : 1),
                                                 "entityId": item.slider.entity_id,
                                                 "feature": item.slider.feature ? item.slider.feature : "",
                                                 "customText": item.text ? item.text : "",
                                                 "showName": item.slider.show_name ? item.slider.show_name : false,
                                                 "showValue": item.slider.show_value === undefined ? true : item.slider.show_value,
                                                 "iconMin": item.slider.icon_min ? item.slider.icon_min : "",
                                                 "iconMax": item.slider.icon_max ? item.slider.icon_max : "",
                                                 "minOverride": item.slider.min,
                                                 "maxOverride": item.slider.max,
                                                 "updateMode": item.slider.update_mode ? item.slider.update_mode : "on_release",
                                                 "sliderStyle": item.slider.style ? item.slider.style : "",
                                                 "sliderColor": item.slider.color ? item.slider.color : "",
                                                 "sliderFill": item.slider.fill ? item.slider.fill : ""
                                             });
                break;
            case "number":
                let numberComponent = Qt.createComponent("qrc:/components/NumberWidget.qml");
                numberComponent.createObject(container, {
                                                 "x": gridSizeW * item.location.x,
                                                 "y": gridSizeH * item.location.y,
                                                 "width": gridSizeW * (item.size ? (item.size.width ? item.size.width : 1) : 1),
                                                 "height": gridSizeH * (item.size ? (item.size.height ? item.size.height : 1) : 1),
                                                 "vertical": (item.size && item.size.height ? item.size.height : 1)
                                                             > (item.size && item.size.width ? item.size.width : 1),
                                                 "entityId": item.number.number_id,
                                                 "customText": item.text ? item.text : "",
                                                 "showName": item.number.show_name ? item.number.show_name : false,
                                                 "displayMode": item.number.display_mode ? item.number.display_mode : "auto",
                                                 "step": item.number.step > 0 ? item.number.step : 0
                                             });
                break;
            case "toggle":
                if (!item.toggle || !item.toggle.entity_id) {
                    console.warn("Ignoring a toggle item without toggle.entity_id");
                    break;
                }
                let toggleComponent = Qt.createComponent("qrc:/components/ToggleWidget.qml");
                toggleComponent.createObject(container, {
                                                 "x": gridSizeW * item.location.x,
                                                 "y": gridSizeH * item.location.y,
                                                 "width": gridSizeW * (item.size ? (item.size.width ? item.size.width : 1) : 1),
                                                 "height": gridSizeH * (item.size ? (item.size.height ? item.size.height : 1) : 1),
                                                 // one cell wide: no room for the label next to the switch
                                                 "narrow": (item.size && item.size.width ? item.size.width : 1) <= 1,
                                                 "entityId": item.toggle.entity_id,
                                                 "feature": item.toggle.feature ? item.toggle.feature : "",
                                                 "customText": item.text ? item.text : "",
                                                 "icon": item.icon ? item.icon : "",
                                                 "showName": item.toggle.show_name === true,
                                                 "labelPosition": item.toggle.label_position === "top" ? "top" : "left"
                                             });
                break;
            case "color_wheel":
                if (!item.color_wheel || !item.color_wheel.entity_id) {
                    console.warn("Ignoring a color wheel item without color_wheel.entity_id");
                    break;
                }
                const colorWheelConfig = ColorWheel.config(item.color_wheel);
                let colorWheelComponent = Qt.createComponent("qrc:/components/ColorWheelWidget.qml");
                colorWheelComponent.createObject(container, {
                                                     "x": gridSizeW * item.location.x,
                                                     "y": gridSizeH * item.location.y,
                                                     "width": gridSizeW * (item.size ? (item.size.width ? item.size.width : 1) : 1),
                                                     "height": gridSizeH * (item.size ? (item.size.height ? item.size.height : 1) : 1),
                                                     "entityId": colorWheelConfig.entityId,
                                                     "customText": item.text ? item.text : "",
                                                     "showName": colorWheelConfig.showName,
                                                     "labelPosition": colorWheelConfig.labelPosition,
                                                     "updateMode": colorWheelConfig.updateMode
                                                 });
                break;
            case "webview":
                // at most one per activity, which the core checks: a second one would load a second page
                if (activityBase.webViewWidgetCreated || !item.webview || !item.webview.webview_id) {
                    console.warn("Ignoring a web view item: one per activity, with a webview_id");
                    break;
                }
                activityBase.webViewWidgetCreated = true;
                let webViewComponent = Qt.createComponent("qrc:/components/WebViewWidget.qml");
                webViewComponent.createObject(container, {
                                                  "x": gridSizeW * item.location.x,
                                                  "y": gridSizeH * item.location.y,
                                                  "width": gridSizeW * (item.size ? (item.size.width ? item.size.width : 1) : 1),
                                                  "height": gridSizeH * (item.size ? (item.size.height ? item.size.height : 1) : 1),
                                                  "entityId": item.webview.webview_id,
                                                  "interactive": item.webview.interactive !== false,
                                                  "zoom": item.webview.zoom ? item.webview.zoom : 0,
                                                  // loaded while its page is the current one and the screen is open
                                                  "pageShown": Qt.binding(function() {
                                                      return container.PathView.isCurrentItem === true
                                                              && activityBase.state === "open";
                                                  })
                                              });
                break;
            case "video_stream":
                if (!item.video_stream || !item.video_stream.entity_id) {
                    console.warn("Ignoring a video stream item without video_stream.entity_id");
                    break;
                }
                let videoStreamComponent = Qt.createComponent("qrc:/components/VideoStreamWidget.qml");
                videoStreamComponent.createObject(container, {
                                                      "x": gridSizeW * item.location.x,
                                                      "y": gridSizeH * item.location.y,
                                                      "width": gridSizeW * (item.size ? (item.size.width ? item.size.width : 1) : 1),
                                                      "height": gridSizeH * (item.size ? (item.size.height ? item.size.height : 1) : 1),
                                                      "entityId": item.video_stream.entity_id,
                                                      "live": item.video_stream.live !== false,
                                                      "fit": item.video_stream.fit ? item.video_stream.fit : "",
                                                      // plays while its page is the current one and the screen is open,
                                                      // with nothing on top of it (an entity of the menu)
                                                      "pageShown": Qt.binding(function() {
                                                          return container.PathView.isCurrentItem === true
                                                                  && activityBase.state === "open"
                                                                  && !containerThird.loaderThird.active;
                                                      })
                                                  });
                break;
            default:
                console.log("Not implemented item type: " + item.type);
                break;
            }
        });
    }

    function updateButtonMapping() {
        let overrideConfig = overrideConfigDefault;

        console.info("Setting up button mappings for activity: " + entityObj.name);
        entityObj.buttonMapping.forEach((buttonMap) => {
                                            if (!overrideConfig[buttonMap.button]) {
                                                overrideConfig[buttonMap.button] =  ({});
                                            }

                                            if (buttonMap.button == "VOICE" && (entityObj.voiceAssistantEntityId != "" || Config.voiceAssistantId != "")) {
                                                console.info("Skipping VOICE button mapping, voice assistant is present");
                                                return;
                                            }

                                            if (buttonMap.short_press) {
                                                // let's setup short press first
                                                let e = EntityController.get(buttonMap.short_press.entity_id);

                                                // a remote and a media player decide what the press, the auto-repeats and the release send;
                                                // every other entity type gets the command at the press, and again while a repeating button is held
                                                const holds = !!e && (e.type === EntityTypes.Remote || e.type === EntityTypes.Media_player);
                                                const cmdId = String(buttonMap.short_press.cmd_id);
                                                const params = buttonMap.short_press.params ? buttonMap.short_press.params : {};
                                                const hasLongPress = !!buttonMap.long_press;
                                                const showVolume = function() {
                                                    if (e.type === EntityTypes.Media_player && e.hasFeature(MediaPlayerFeatures.Volume_up_down)
                                                            && (buttonMap.button === "VOLUME_UP" || buttonMap.button === "VOLUME_DOWN")) {
                                                        volume.start(e, buttonMap.button === "VOLUME_UP");
                                                    }
                                                }

                                                if (holds) {
                                                    EntityController.loadFeatures(buttonMap.short_press.entity_id);
                                                }

                                                console.info(entityObj.name + " button mapping short press: " + buttonMap.button + " -> " + JSON.stringify(buttonMap.short_press));

                                                overrideConfig[buttonMap.button]["pressed"] = function() {
                                                    if (!e) {
                                                        return;
                                                    }
                                                    if (holds) {
                                                        showVolume();
                                                        e.mappedButtonPressed(buttonMap.button, cmdId, params, hasLongPress);
                                                    } else {
                                                        activityBase.triggerCommand(buttonMap.short_press.entity_id, buttonMap.short_press.cmd_id, buttonMap.short_press.params);
                                                    }
                                                }

                                                // without them, ButtonNavigation repeats the press of a repeating button
                                                overrideConfig[buttonMap.button]["pressed_repeat"] = !holds ? undefined : function() {
                                                    if (e) {
                                                        showVolume();
                                                        e.mappedButtonRepeated(buttonMap.button);
                                                    }
                                                }

                                                overrideConfig[buttonMap.button]["released"] = !holds ? undefined : function() {
                                                    if (e) {
                                                        e.mappedButtonReleased(buttonMap.button);
                                                    }
                                                }
                                            }

                                            if (buttonMap.long_press) {
                                                // now tackle the long press
                                                let eL = EntityController.get(buttonMap.long_press.entity_id);

                                                console.info(entityObj.name + " button mapping long press: " + buttonMap.button + " -> " + JSON.stringify(buttonMap.long_press));

                                                overrideConfig[buttonMap.button]["long_press"] = function() {
                                                    if (eL) {
                                                        activityBase.triggerCommand(buttonMap.long_press.entity_id, buttonMap.long_press.cmd_id, buttonMap.long_press.params);
                                                    }
                                                }
                                            }
                                        });

        // assigned to the screen's own property, not to buttonNavigation: the base binds the
        // navigation to it and drops it while the entity is unavailable
        activityBase.overrideConfig = overrideConfig;
    }

    function updateSliderConfig() {
        // "default" is passed through: TouchSlider resolves it to the feature that
        // fits the target entity's type once the entity (and its type) is known
        touchSlider.feature = entityObj.sliderConfig.entityFeature;
        touchSlider.entityObj = entityObj.sliderConfig.entityId === "default" ? activityBase.mediaWidgetEntityObj : EntityController.get(entityObj.sliderConfig.entityId);
        touchSlider.active = entityObj.sliderConfig.enabled;
    }

    function updateVoiceAssistantConfig() {
        if (entityObj.voiceAssistantEntityId == "") {
            return;
        }

    }

    function powerOff() {
        if (Power.powerMode == PowerModes.Normal || Power.powerMode == PowerModes.Idle) {
            activityBase.powerOffCommand();
            return;
        }

        activityBase.powerOffPressed = true;
        powerOffPressTimeout.start();
    }

    function powerOffCommand() {
        checkActivityReadiness(entityObj, false, function(activityObj) {
            activityObj.turnOff();

            // the page can be gone by the time the check is through: the wait and the prompt both take
            // their time, and QML nulls a reference to a destroyed object
            if (activityBase) {
                activityBase.close();
            }
        });
    }

    Component.onCompleted: {
        updateButtonMapping();
        updateSliderConfig();
        updateVoiceAssistantConfig();
        setupMenuNavigation();
        root.isActivityOpen = true;

        if (activityBase.openFixStates) {
            // once the screen has slid into view
            ui.setTimeOut(500, () => {
                              showMenuPage(1);
                              activityMenu.open();
                          });
        }
    }

    Timer {
        id: powerOffPressTimeout
        running: false
        // how long a power press made on a sleeping remote stays armed while it waits for the wakeup to be
        // reported. A wakeup that takes longer than the window configured under Power would otherwise drop
        // the press, which is the very case the window is there for
        interval: Math.max(2000, EntityController.resumeTimeout)
        repeat: false
        onTriggered: activityBase.powerOffPressed = false
    }

    Connections {
        target: EntityController
        ignoreUnknownSignals: true

        function onResumewindowChanged() {
            if (!activityBase.resumeWindow && EntityController.resumeWindow == true && activityBase.powerOffPressed) {
                activityBase.powerOffCommand();
                activityBase.powerOffPressed = false;
                powerOffPressTimeout.stop();
            }

            activityBase.resumeWindow = EntityController.resumeWindow;
        }
    }

    Connections {
        target: entityObj
        ignoreUnknownSignals: true

        function onButtonMappingChanged() {
            updateButtonMapping();
        }

        function onUiConfigChanged() {
            activityBase.pages = entityObj.ui.pages;
            activityBase.defaultBackground = entityObj.ui.background;
        }

        function onSliderConfigChanged() {
            console.info("Updating slider config");
            console.info("Slider enabled", entityObj.sliderConfig.enabled);
            console.info("Slider entity id", entityObj.sliderConfig.entityId);
            console.info("Slider entity feature", entityObj.sliderConfig.entityFeature);
            updateSliderConfig();
        }

        function onVoiceAssistantEntityIdChanged() {
            updateVoiceAssistantConfig();
        }
    }

    property var overrideConfigDefault: {
        "DPAD_LEFT": {
            "pressed": function() {
                uiPages.decrementCurrentIndex();
            }
        },
        "DPAD_RIGHT": {
            "pressed": function() {
                uiPages.incrementCurrentIndex();
            }
        },
        "POWER": {
            "pressed": function() {
                activityBase.powerOff();
            }
        },
        "VOICE": {
            "long_press": function() {
                voice.start(entityObj.voiceAssistantEntityId, entityObj.voiceAssistantProfileId);
            },
            "released": function() {
                voice.stop();
            }
        }
    }

    // the backgrounds of the pages, drawn under everything else of the screen and moving with the pages
    Components.UiPageBackground {
        anchors.fill: parent
        pages: activityBase.pages
        defaultBackground: activityBase.defaultBackground
        offset: uiPages.offset
        count: uiPages.count
        currentIndex: uiPages.currentIndex
    }

    Rectangle {
        id: title
        width: parent.width
        height: 80
        // the header turns red when the run failed
        readonly property bool alert: entityObj.state === ActivityStates.Error || entityObj.state === ActivityStates.Timeout
        color: title.alert ? colors.red : colors.transparent

        Components.Icon {
            id: iconOpen
            icon: entityObj.icon
            color: colors.offwhite
            anchors { left: parent.left; verticalCenter: parent.verticalCenter }
            size: 70
        }

        Item {
            // up to the status row, which grows with the icons it shows
            width: Math.min(parent.width - 200, titleStatus.x - x - 10)
            height: childrenRect.height
            anchors { left: iconOpen.right; leftMargin: 10; verticalCenter: parent.verticalCenter; }

            // both texts take the width of the container, otherwise they do not elide and run under the icons
            Text {
                id: titleOpen
                width: parent.width
                text: entityObj.name
                wrapMode: Text.WrapAtWordBoundaryOrAnywhere
                elide: Text.ElideRight
                maximumLineCount: 1
                color: colors.offwhite
                opacity: iconOpen.opacity
                font: fonts.primaryFont(24, "Medium")
            }

            Text {
                id: titleDesc
                //: Tap to close menu, tap to see more or, after a failed run, tap to fix the state
                text: activityMenu.opened ? qsTr("Tap to close") : (title.alert ? qsTr("Tap to fix") : qsTr("Tap for more"))
                width: parent.width
                height: visible ? implicitHeight : 0
                wrapMode: Text.WrapAtWordBoundaryOrAnywhere
                elide: Text.ElideRight
                maximumLineCount: 1
                // the dim grey is tuned for the black background and unreadable on the red bar
                color: title.alert ? colors.offwhite : colors.light
                opacity: iconOpen.opacity
                anchors { left: parent.left; top: titleOpen.bottom; topMargin: -5 }
                font: fonts.caption()
            }
        }

        Components.HapticMouseArea {
            anchors.fill: parent
            onClicked: {
                if (activityMenu.opened) {
                    closeMenu();
                } else {
                    openMenu();
                }
            }
        }

        // the status row of every entity screen title: integration, wifi and battery icons side by side
        EntityComponents.TitleStatus {
            id: titleStatus
            anchors { right: parent.right; rightMargin: 60; verticalCenter: parent.verticalCenter }
            integrationDisconnected: activityBase.integrationDisconnected
        }
    }

    PathView {
        id: uiPages
        width: parent.width
        height: parent.height - title.height
        anchors { horizontalCenter: parent.horizontalCenter; top: title.bottom }
        interactive: uiPages.count > 1

        snapMode: PathView.SnapToItem
        highlightRangeMode: PathView.StrictlyEnforceRange
        highlightMoveDuration: 200

        maximumFlickVelocity: 6000
        flickDeceleration: 1000

        model: pages
        cacheItemCount: 5
        delegate: uiPage

        path: Path {
            startX: -uiPages.width / 2 * (uiPages.count - 1)
            startY: uiPages.height / 2

            PathLine { x: -(uiPages.width / 2 * (uiPages.count - 1)) + (uiPages.width * uiPages.count); y: uiPages.height / 2 }
        }

        preferredHighlightEnd: 0.5
        preferredHighlightBegin: 0.5
    }

    PageIndicator {
        currentIndex: uiPages.currentIndex
        count: uiPages.count
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        visible: uiPages.count > 1
        padding: 0

        delegate: Component {
            Rectangle {
                width: 12; height: 12
                radius: 6
                color: colors.offwhite
                opacity: index == uiPages.currentIndex ? 1 : 0.6
            }
        }
    }

    EntityComponents.DropDownMenu {
        id: activityMenu

        SwipeView {
            id: extraContent
            anchors.fill: parent
            interactive: false

            Item {
                Components.HapticMouseArea {
                    id: fixStatesButton
                    width: parent.width
                    height: 100

                    onClicked: {
                        showMenuPage(1);
                    }

                    Components.Selectable {
                        style: "fill"
                        selected: activityBase.menuSelected === 0
                        anchors { leftMargin: 10; rightMargin: 10 }
                    }

                    Components.Icon {
                        id: iconIssue
                        color: colors.offwhite
                        icon: "uc:triangle-exclamation"
                        anchors { left: parent.left; leftMargin: 10; verticalCenter: parent.verticalCenter }
                        size: 80
                    }

                    Text {
                        //: Title referring to fixing device states that might out of sync
                        text: qsTr("Fix states")
                        wrapMode: Text.WrapAtWordBoundaryOrAnywhere
                        elide: Text.ElideRight
                        maximumLineCount: 2
                        color: colors.offwhite
                        anchors { left: iconIssue.right; leftMargin: 20; verticalCenter: parent.verticalCenter }
                        font: fonts.primaryFont(30)
                    }

                    Components.Icon {
                        color: colors.offwhite
                        icon: "uc:arrow-right"
                        anchors { right: parent.right; rightMargin: 10; verticalCenter: parent.verticalCenter }
                        size: 80
                    }
                }

                Text {
                    id: entityListTitle
                    wrapMode: Text.WordWrap
                    color: colors.light
                    text: qsTr("Quickly access entities included in this activity:")
                    anchors { left: parent.left; leftMargin: 20; right: parent.right; rightMargin: 20; top: fixStatesButton.bottom; topMargin: 20 }
                    font: fonts.secondaryFont(24)
                    lineHeight: 0.8
                }

                ListView {
                    id: includedEntitiesList
                    anchors { left: parent.left; right: parent.right; top: entityListTitle.bottom; topMargin: 30; bottom: parent.bottom }

                    highlightMoveDuration: 200
                    maximumFlickVelocity: 6000
                    flickDeceleration: 1000

                    model: entityObj.includedEntities
                    delegate: includedEntityItem
                    clip: true
                }
            }

            Item {
                Components.HapticMouseArea {
                    id: backButton
                    width: parent.width
                    height: 100
                    anchors.top: parent.top

                    onClicked: {
                        showMenuPage(0);
                    }

                    Components.Selectable {
                        style: "fill"
                        selected: activityBase.menuSelected === 0
                        anchors { leftMargin: 10; rightMargin: 10 }
                    }

                    Components.Icon {
                        id: iconIssueBack
                        color: colors.offwhite
                        icon: "uc:arrow-left"
                        anchors { left: parent.left; leftMargin: 10; verticalCenter: parent.verticalCenter }
                        size: 80
                    }

                    Text {
                        //: Caption to go back
                        text: qsTr("Back")
                        wrapMode: Text.WrapAtWordBoundaryOrAnywhere
                        elide: Text.ElideRight
                        maximumLineCount: 2
                        color: colors.offwhite
                        anchors { left: iconIssueBack.right; leftMargin: 20; verticalCenter: parent.verticalCenter }
                        font: fonts.primaryFont(30)
                    }
                }

                ListView {
                    id: fixedEntitiesList
                    anchors { top: backButton.bottom; bottom: parent.bottom; left: parent.left; right: parent.right }

                    highlightMoveDuration: 200
                    maximumFlickVelocity: 6000
                    flickDeceleration: 1000
                    clip: true

                    // the activity itself first, then only entities with an on/off state: sensors, buttons,
                    // macros etc. are left out
                    model: [entityObj.id].concat(entityObj.fixableEntities)
                    delegate: fixedEntityItem

                    Text {
                        //: Shown in the "Fix states" list if none of the activity's entities has an on/off state
                        text: qsTr("None of the entities in this activity has an On/Off state that could be fixed")
                        color: colors.light
                        font: fonts.secondaryFont(24)
                        width: parent.width - 40
                        wrapMode: Text.WordWrap
                        horizontalAlignment: Text.AlignHCenter
                        anchors.centerIn: parent
                        visible: fixedEntitiesList.count === 1
                    }
                }
            }
        }
    }

    Component {
        id: uiPage

        Item {
            id: gridContainer
            width: uiPages.width
            height: uiPages.height

            Component.onCompleted: {
                parsePageItems(pages[index], index, gridContainer)
            }

            Text {
                id: noComponentstitle
                text: qsTr("Empty page")
                color: colors.offwhite
                font: fonts.secondaryFont(26)
                width: parent.width - 40
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                anchors.centerIn: parent
                anchors.verticalCenterOffset: -100
                visible: pages[index].items.length === 0
            }

            Text {
                text: qsTr("You can add UI elements via the Web Configurator")
                color: colors.light
                font: fonts.secondaryFont(26)
                width: parent.width - 40
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                anchors { top: noComponentstitle.bottom; topMargin: 10; horizontalCenter: parent.horizontalCenter }
                visible: pages[index].items.length === 0
            }
        }
    }

    Component {
        id: includedEntityItem

        Components.HapticMouseArea {
            id: includedEntityRoot
            width: includedEntitiesList.width
            height: 100

            Component.onCompleted: {
                entity = EntityController.get(modelData)
            }

            property QtObject entity

            function activate() {
                // a web view or video stream opens like its `open` command (main.qml): on top of the activity, whose
                // button mapping it keeps (a web view for the `pass` buttons, POWER and VOICE)
                if (entity.type === EntityTypes.Webview || entity.type === EntityTypes.Video_stream) {
                    openWebView(entity.id);
                    return;
                }
                loadThirdContainer(EntityController.screenUrl(entity), { "entityId": entity.id, "entityObj": entity });
            }

            onClicked: {
                activate();
            }

            Components.Selectable {
                style: "fill"
                selected: includedEntityRoot.ListView.isCurrentItem && activityBase.menuSelected > 0
                anchors { leftMargin: 10; rightMargin: 10 }
            }

            Components.Icon {
                id: includedEntityItemIcon
                color: colors.offwhite
                icon: entity.icon
                anchors { left: parent.left; leftMargin: 10; verticalCenter: parent.verticalCenter }
                size: 80
            }

            Text {
                text: entity.name
                wrapMode: Text.WrapAtWordBoundaryOrAnywhere
                elide: Text.ElideRight
                maximumLineCount: 2
                color: colors.offwhite
                anchors { left: includedEntityItemIcon.right; leftMargin: 20; right: parent.right; rightMargin: 20; verticalCenter: parent.verticalCenter }
                font: fonts.primaryFont(30)
            }
        }
    }

    Component {
        id: fixedEntityItem

        Components.HapticMouseArea {
            id: fixedEntityRoot
            width: fixedEntitiesList.width
            height: fixedEntityItemIcon.size / 2 + fixedEntityItemData.height

            Component.onCompleted: {
                entity = EntityController.get(modelData)
            }

            property QtObject entity
            // the first row is the activity itself
            readonly property bool isActivity: modelData === entityObj.id
            readonly property bool alert: isActivity && entity && (entity.state === ActivityStates.Error || entity.state === ActivityStates.Timeout)

            function activate() {
                // state 0 is Unavailable for every entity type with an on/off state; the core refuses it
                if (entity.state === 0) {
                    ui.createNotification(qsTr("%1 is unavailable, its state cannot be changed").arg(entity.name), true);
                    return;
                }
                // the core refuses to change the state while a sequence is still running
                if (isActivity && entity.state === ActivityStates.Running) {
                    ui.createNotification(qsTr("%1 is running, its state cannot be changed").arg(entity.name), true);
                    return;
                }
                fixStatePopup.openFor(entity, isActivity);
            }

            onClicked: {
                activate();
            }

            Components.Selectable {
                id: fixedEntityRootSelection
                style: "fill"
                selected: fixedEntityRoot.ListView.isCurrentItem && activityBase.menuSelected > 0
                anchors { leftMargin: 10; rightMargin: 10 }
            }

            Components.Icon {
                id: fixedEntityItemIcon
                color: colors.offwhite
                icon: entity.icon
                anchors { left: parent.left; leftMargin: 10; verticalCenter: parent.verticalCenter }
                size: 80
            }

            Item {
                id: fixedEntityItemData
                height: childrenRect.height
                anchors { left: fixedEntityItemIcon.right; leftMargin: 20; right: parent.right; rightMargin: 20; verticalCenter: parent.verticalCenter }

                Text {
                    id: fixedEntityItemName
                    text: entity.name
                    wrapMode: Text.WrapAtWordBoundaryOrAnywhere
                    elide: Text.ElideRight
                    maximumLineCount: 2
                    color: colors.offwhite
                    anchors { left: parent.left; right: parent.right }
                    font: fonts.primaryFont(30)
                }

                Text {
                    id: fixedEntityItemState
                    //: Device state
                    text: qsTr("State: %1").arg(entity ? entity.stateAsString : "")
                    width: parent.width
                    wrapMode: Text.WrapAtWordBoundaryOrAnywhere
                    elide: Text.ElideRight
                    maximumLineCount: 1
                    // on the selection fill everything is drawn in the primary text colour
                    color: fixedEntityRootSelection.shown ? colors.textPrimary
                                                          : fixedEntityRoot.alert ? colors.red : colors.light
                    anchors { left: parent.left; top: fixedEntityItemName.bottom }
                    font: fonts.secondaryFont(22)
                }
            }

            // separates the activity from its devices
            Rectangle {
                width: parent.width - 40
                height: 1
                color: colors.medium
                anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter }
                visible: fixedEntityRoot.isActivity
            }
        }
    }

    Components.TouchSlider {
        id: touchSlider
        parent: Overlay.overlay
    }

    Components.PopupMenu {
        id: fixStatePopup
        parent: Overlay.overlay

        function openFor(entity, isActivity) {
            fixStatePopup.title = isActivity
                    //: Popup title when fixing the state of an activity. %1 is the activity name
                    ? qsTr("Set the state of %1. No command is sent to the devices.").arg(entity.name)
                    //: Popup title when fixing the state of an entity. %1 is the entity name
                    : qsTr("Set the state of %1. No command is sent to the device.").arg(entity.name);
            const entityId = entity.id;
            fixStatePopup.menuItems = [
                {
                    title: isActivity
                           //: Button. Mark the activity as running without sending any command
                           ? qsTr("Activity is on")
                           //: Button. Mark the device as switched on without sending a command
                           : qsTr("Device is on"),
                    icon: "uc:power-on",
                    callback: function() { EntityController.setEntityState(entityId, true); }
                },
                {
                    title: isActivity
                           //: Button. Mark the activity as stopped without sending any command
                           ? qsTr("Activity is off")
                           //: Button. Mark the device as switched off without sending a command
                           : qsTr("Device is off"),
                    icon: "uc:power-off",
                    callback: function() { EntityController.setEntityState(entityId, false); }
                }
            ];
            fixStatePopup.open();
        }
    }
}

// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtQml.Models 2.1
import QtGraphicalEffects 1.0

import Entity.Controller 1.0
import Group.Controller 1.0
import Entity.Activity 1.0
import Entity.MediaPlayer 1.0
import Haptic 1.0

import HwInfo 1.0
import Config 1.0
import Power 1.0

import "qrc:/components" as Components
import "qrc:/components/entities/media_player" as MediaPlayerComponents
import "qrc:/components/entities/activity" as ActivityComponents

ListView {
    id: page
    maximumFlickVelocity: 6000
    flickDeceleration: 1000
    highlightMoveDuration: 200
    cacheBuffer: 260 * 4
    pressDelay: 200
    keyNavigationEnabled: false

    model: visualModel
    header: header
    currentIndex: 0

    // SPIKE 7: the status bar floats over the top 40 px of this view, and the view is the whole
    // panel, so a d-pad step that puts the selected tile at the view's top puts its first 40 px
    // behind the status bar. ApplyRange keeps the current item between the bar and the bottom edge
    // and moves the content only when it has to, so flick scrolling behaves exactly as before.
    // On the first tile the range is released and the view goes back to the very top, so stepping up
    // brings the header back. Kept on, the range holds the first tile 40 px down the screen and the
    // header - the picture and the clock - can never be reached with the keys at all.
    highlightRangeMode: page.currentIndex === 0 ? ListView.NoHighlightRange : ListView.ApplyRange
    preferredHighlightBegin: statusBar.height
    preferredHighlightEnd: page.height - (page.currentItem ? page.currentItem.height : 130)

    // The selection must always point at a tile: the main container's key handlers dereference the
    // current item. The item list is rewritten when the page is saved after a reorder and shrinks
    // when a tile is removed, and both can leave currentIndex past the end - with the keypad there
    // is no tap to select a tile again, so the page went dead until a page change.
    function clampCurrentIndex() {
        if (page.count > 0 && page.currentIndex >= page.count) {
            page.currentIndex = page.count - 1;
        }
    }

    // Deferred: the index is pushed past the end from inside the model change, and the view has to
    // finish that change before the index is moved again - moved right away, it ended on a valid
    // index without a current item.
    onCountChanged: Qt.callLater(clampCurrentIndex)
    onCurrentIndexChanged: {
        Qt.callLater(clampCurrentIndex);

        // Stepping up onto the first tile shows the header again. Without this the view stops with
        // the header off the screen, because nothing in a ListView scrolls to a header: it is not an
        // item, so no highlight range can reach it.
        if (page.currentIndex === 0) {
            Qt.callLater(function() { page.contentY = page.originY; });
        }
    }

    /// Where the page's content starts under the scene: higher with a player on, because the block
    /// has more to say and reaches further up into the picture.
    // NOT from headerItem: a ListView's headerItem has no change notification, so a binding on it is
    // evaluated once, before the header exists, and never again. That left blockTop at its no-card
    // value for the whole life of the page - which is why the fade finished 30 px too high and the
    // block sat over a picture that was still visible. The model answers the same question and does
    // notify.
    readonly property bool cardShown: pageActivities && pageActivities.count > 0
                                      && Config.enableActivityBar

    readonly property int blockTop: page.cardShown ? 230 : 260

    signal draggedDownYChanged(int contentY, int treshold)

    property string title: pageName
    property string _id: pageId
    property QtObject items: pageItems
    property bool _isCurrentItem: pages.currentItem._id === page._id

    // Every page is a room (casa-home-screen, D13): a page is already named, already holds entities and
    // groups, already carries its own background image and is already what the user swipes between, so
    // "a room the user can treat almost like the home screen" is a page with this treatment on it.
    // This was the FIRST page's privilege (D4, superseded); tying it to a position was the mistake.
    readonly property bool isRoomPage: Config.roomPages
    // The large clock is drawn: on the home page, once the time is known (ADR 0015) and outside reorder mode. The
    // status bar reads this to keep one clock on the screen at a time.
    // One scene per WAKE (casa-home-screen, Q-2). A rotation would be wasted on this device: it is
    // awake for seconds at a time, so a timer only ever shows one scene per pickup anyway. Picking
    // when the display comes on costs one decode and lands the change where nobody can see it
    // happen - the screen was off.
    property string sceneId: ""

    function pickScene() {
        if (ui.scenes.length === 0) {
            return;
        }

        // not the one that was just up: the same picture twice running reads as the thing being stuck
        let next = page.sceneId;

        for (let tries = 0; tries < 8 && (next === page.sceneId || next === ""); tries++) {
            next = ui.scenes[Math.floor(Math.random() * ui.scenes.length)];

            if (ui.scenes.length === 1) {
                break;
            }
        }

        page.sceneId = next;
    }

    Component.onCompleted: page.pickScene()

    Connections {
        target: Power
        ignoreUnknownSignals: true

        // Into Normal from anything else is the display coming on: dimmed in Idle, off in Low_power
        // and Suspend (system/power.h). Normal to Normal is not a wake and must not change the scene
        // under someone who is looking at it.
        function onPowerModeChanged(fromPowerMode, toPowerMode) {
            if (toPowerMode === Power.Normal && fromPowerMode !== Power.Normal) {
                page.pickScene();
            }
        }
    }

    // casa's rule, on our own measurements: over a bright band the chrome goes dark, because light
    // text on a pale picture cannot be read. 0.42 is casa's threshold (casa-v3-scenes.js).
    readonly property bool darkChromeOverSky: page.sceneId !== ""
                                              && ui.sceneLuminance(page.sceneId, "sky") >= 0.42
    readonly property bool darkChromeOverBlock: page.sceneId !== ""
                                                && ui.sceneLuminance(page.sceneId, "low") >= 0.42

    readonly property bool largeClockShown: page.isRoomPage && ui.largeClockText !== ""
                                            && page.sceneId !== "" && !ui.editMode

    // The button mapping of the header's current activity or media player, which takes VOLUME, MUTE, PLAY, ... while
    // the main screen has the input; null without one. For a screen over the main screen that passes such a button on:
    // the fullscreen web view when the volume buttons keep their function (Webview.qml).
    function headerButtonConfig() {
        return page.headerItem && page.headerItem.buttonConfig ? page.headerItem.buttonConfig() : null;
    }

    property bool blockDraggedDownSignal: false
    // Disables the contentY animation so the header resize logic can follow the
    // top of the view instantly, frame by frame, instead of lagging behind.
    property bool suppressContentYAnimation: false

    Behavior on height {
        NumberAnimation { easing.type: Easing.OutExpo; duration: 500 }
    }

    Behavior on contentY {
        enabled: !page.suppressContentYAnimation
        NumberAnimation { easing.type: Easing.OutExpo; duration: 500 }
    }

    /** KEYPAD REORDERING (edit mode) **/
    // DPAD_MIDDLE picks the selected tile up, UP / DOWN then move it, DPAD_MIDDLE drops it. Driven
    // by the main container's button navigation.
    property int heldIndex: -1

    function toggleHeld() {
        if (page.count === 0) {
            return;
        }

        Haptic.play(Haptic.Click);
        page.heldIndex = page.heldIndex < 0 ? page.currentIndex : -1;
    }

    function moveHeld(delta) {
        const to = page.heldIndex + delta;
        if (page.heldIndex < 0 || to < 0 || to >= page.count) {
            return;
        }

        pageItems.swapData(page.heldIndex, to);
        page.heldIndex = to;
        page.currentIndex = to;
    }

    Connections {
        target: ui
        ignoreUnknownSignals: true

        function onEditModeChanged() {
            page.heldIndex = -1;

            if (!page._isCurrentItem) {
                return;
            }

            if (!ui.editMode) {
                ui.updatePageItems(pageId)
                containerMain.item.pages.interactive = true;
            } else {
                containerMain.item.pages.interactive = false;
            }
        }
    }

    Connections {
        target: Config
        ignoreUnknownSignals: true

        function onEnableActivityBarChanged() {
            page.headerItem.reCalculateHeaderHeight();
        }
    }

    // Becoming or ceasing to be the home page changes which heights the header may take, so it has to be measured
    // again: the setting was switched, or the pages were reordered and the first one is another page now.
    onIsRoomPageChanged: {
        if (page.headerItem) {
            page.headerItem.reCalculateHeaderHeight();
        }
    }

    onVerticalVelocityChanged: {
        if (Math.abs(verticalVelocity) > 2500 && !blockDraggedDownSignal) {
            blockDraggedDownSignal = true;
        }
    }

    onFlickingChanged: {
        if (!flicking && blockDraggedDownSignal) {
            blockDraggedDownSignal = false;
        }
    }

    onContentYChanged: {
        if (!blockDraggedDownSignal) {
            draggedDownYChanged(contentY, headerItem.height + 100);
        }
    }

    on_IsCurrentItemChanged: {
        if (!page._isCurrentItem) {
            ui.setTimeOut(100, () =>{ page.currentIndex = 0; });
            if (ui.editMode) {
                ui.editMode = false;
            }
        }
    }

    DelegateModel {
        id: visualModel
        model: pageItems
        delegate: listItem
    }

    // header
    Component {
        id: header

        Item {
            id: headerContainer
            width: ListView.view.width
            height: 260
            property int targetHeight: 260
            // While the header animates its height (e.g. album art appearing or
            // disappearing when a media player starts/stops) the scroll position
            // is preserved: a page that sits at the top keeps following the top,
            // a page scrolled into its content is left alone because the view
            // already keeps the items in place when the header resizes.
            property bool pinToTop: false
            //            clip: true

            readonly property bool cardShown: activityList.count > 0 && Config.enableActivityBar

            // the button mapping of the current activity or media player of the header (headerButtonConfig())
            function buttonConfig() {
                return activityList.currentItem ? activityList.currentItem.buttonNavigation.defaultConfig : null;
            }

            function reCalculateHeaderHeight() {
                const hasMediaComponent = activityList.currentItem && activityList.currentItem.hasMediaComponent;
                const base = ui.pageHeaderHeight(activityList.count > 0 && Config.enableActivityBar,
                                                 hasMediaComponent === true, page.isRoomPage);
                // SPIKE 3: 56 of black + the 275 band = 331, which is 71 more than the plain 260. The
                // same 71 on the 440 case leaves the card its 180 below the band.
                // SPIKE 6: with nothing playing the page starts 60 px INSIDE the band, in the part the
                // header's gradient has already taken to black, so the picture fades into the first
                // tile instead of ending above it. With a card there, the card needs the room.
                const playing = activityList.count > 0 && Config.enableActivityBar;
                // SPIKE 10: measured - the picture fades out at 330 and the first tile's fill began at 398,
                // so 68 px of the gap was dead. With nothing playing the page now starts at 290 and the
                // picture's dark bottom falls behind the first translucent tile, which is the fade the
                // tiles were made translucent for. Playing: 104 of card, 12 for the bar, 34 for the dots.
                const nextHeight = page.largeClockShown ? page.blockTop + (playing ? 208 : 0) : base;

                if (headerContainer.height === nextHeight) {
                    return;
                }

                // The header lives above the first item, so the top of the view
                // is contentY === originY (a negative value the size of the
                // header), not 0. Only pin when the page really is at the top,
                // and never while a finger is on the screen: the pull down
                // gesture must not be fought by the header animation.
                headerContainer.pinToTop = !page.dragging && page.contentY <= page.originY + 1;
                // Pinning adjusts contentY every frame to track the growing or
                // shrinking header, so bypass the contentY animation meanwhile.
                page.suppressContentYAnimation = headerContainer.pinToTop;

                headerContainer.targetHeight = nextHeight;
                headerContainer.height = nextHeight;
            }

            Component.onCompleted: {
                reCalculateHeaderHeight();
            }

            onHeightChanged: {
                if (!headerContainer.pinToTop) {
                    return;
                }

                // originY already reflects the new header size here, so the page
                // stays glued to the top of the header while it animates.
                page.contentY = page.originY;

                if (headerContainer.height === headerContainer.targetHeight) {
                    headerContainer.pinToTop = false;
                    page.suppressContentYAnimation = false;
                }
            }

            Behavior on height {
                NumberAnimation { easing.type: Easing.OutExpo; duration: 500 }
            }

            Image {
                id: headerImage
                width: parent.width
                height: page.largeClockShown ? 387 : parent.height  // SPIKE 16: 331 + 56 of overscan
                anchors.topMargin: page.largeClockShown ? -56 : 0    // SPIKE 16
                source: page.largeClockShown ? ui.sceneDir + "/scene-" + page.sceneId + ".jpg"
                                            : resource.getBackgroundImage(pageImage)  // SPIKE
                // The top 480 x 275 part of a taller image, empty for any other image. That part is decoded at the scale
                // the header gives a 480 x 275 image; the clip rect is in the coordinates of the scaled image.
                readonly property rect headerClip: page.largeClockShown ? Qt.rect(0, 0, 0, 0)  // SPIKE
                                                                       : resource.getBackgroundImageClip(pageImage)
                readonly property real headerClipScale: headerClip.width > 0
                                                        ? Math.max(width / headerClip.width, height / headerClip.height)
                                                        : 1
                sourceClipRect: headerClip.width > 0 ? Qt.rect(0, 0, Math.round(headerClip.width * headerClipScale),
                                                               Math.round(headerClip.height * headerClipScale))
                                                     : undefined
                sourceSize: page.largeClockShown ? Qt.size(480, 275)  // SPIKE
                          : headerClip.width > 0 ? Qt.size(Math.round(headerClip.width * headerClipScale), 0)
                                                 : Qt.size(parent.width, parent.height)
                asynchronous: true
                fillMode: Image.PreserveAspectCrop
                cache: true
                visible: pageImage != "" || page.largeClockShown  // SPIKE
                anchors.top: parent.top

                Rectangle {
                    visible: headerImage.visible
                    anchors.fill: parent
                    color: colors.black; opacity: page.largeClockShown ? 0.25 : 0.7  // SPIKE
                }

                // The stock header's fade, untouched for every page without a scene.
                LinearGradient {
                    visible: headerImage.visible && !page.largeClockShown
                    anchors.fill: parent
                    start: Qt.point(0, headerImage.height * 0.6)
                    end: Qt.point(0, headerImage.height)
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: colors.transparent }
                        GradientStop { position: 1.0; color: colors.black }
                    }
                }

                layer.enabled: headerImage.visible
                layer.effect: OpacityMask {
                    maskSource:
                        Rectangle {
                        id: opacityMask
                        width: headerImage.width; height: headerImage.height
                        radius: statusBar.height / 2
                    }
                }

            }

            Components.HapticMouseArea {
                anchors.fill: parent

                onClicked: {
                    if (!ui.editMode) {
                        loadSecondContainer("qrc:/components/PageSelector.qml", { currentPage: pageName });
                    } else {
                        ui.editMode = false;
                    }
                }
            }

            ColumnLayout {
                width: parent.width
                // SPIKE 9: above the scene, so the block can sit over the picture's dark bottom
                // instead of being cut by the cut-out, which is declared after this and so paints
                // over everything in it.
                z: 1
                height: parent.height - (page.largeClockShown ? page.blockTop : 0)   // SPIKE 13
                anchors.top: parent.top
                anchors.topMargin: page.largeClockShown ? page.blockTop : 0          // SPIKE 13
                spacing: 0

                // The home page's clock, where that page's name would be: hours and minutes, never the meridiem,
                // at the design system's clock size (docs/design-system.md section 4). The page keeps its name in
                // the status bar on scroll and in the page selector.
                Text {
                    id: clockText

                    visible: false  // SPIKE: the depth clock below draws it instead
                    Layout.fillWidth: true
                    Layout.fillHeight: activityList.count == 0
                    Layout.preferredHeight: 200
                    Layout.topMargin: activityList.count > 0 && Config.enableActivityBar ? 10 : 0
                    Layout.leftMargin: 20
                    Layout.rightMargin: 20

                    color: colors.textPrimary
                    text: ui.largeClockText
                    verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignHCenter
                    font: fonts.display(150)
                }

                Text {
                    id: titleText

                    visible: !page.largeClockShown  // SPIKE
                    Layout.fillWidth: true
                    Layout.fillHeight: activityList.count == 0
                    Layout.topMargin: activityList.count > 0 && Config.enableActivityBar ? 60 : 0
                    Layout.leftMargin: 10
                    Layout.rightMargin: 10

                    color: colors.offwhite
                    text: title
                    wrapMode: Text.WordWrap
                    elide: Text.ElideRight
                    maximumLineCount: 2
                    verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignHCenter
                    font: fonts.primaryFont(60, "Light")
                    lineHeight: 0.8
                }

                ListView {
                    id: activityList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.topMargin: 10
                    Layout.leftMargin: 10
                    Layout.rightMargin: 10

                    orientation: ListView.Horizontal
                    snapMode: ListView.SnapOneItem
                    highlightRangeMode: ListView.StrictlyEnforceRange
                    maximumFlickVelocity: 6000
                    flickDeceleration: 1000
                    highlightMoveDuration: 200
                    pressDelay: 100
                    keyNavigationEnabled: false
                    clip: true

                    visible: activityList.count > 0 && !ui.editMode && Config.enableActivityBar
                    model: pageActivities

                    onCountChanged: {
                        headerContainer.reCalculateHeaderHeight();
                    }

                    onCurrentItemChanged: {
                        headerContainer.reCalculateHeaderHeight();
                    }

                    delegate: Components.HapticMouseArea {
                        id: activityListItem
                        width: ListView.view.width
                        height: ListView.view.height

                        property QtObject entity: QtObject
                        property QtObject mediaComponentEntity: QtObject
                        property bool _isCurrentItem: ListView.isCurrentItem
                        property bool _touchSliderActive: !isSecondContainerLoaded && page._isCurrentItem && activityListItem._isCurrentItem

                        on_TouchSliderActiveChanged: {
                            touchSlider.active = _touchSliderActive;
                        }

                        property alias entityIcon: entityIcon
                        property alias buttonNavigation: headerButtonNavigation
                        property bool hasMediaComponent: false
                        // 420 is the artwork hero of an ordinary page; the home page keeps the compact 180, because
                        // its header stays 440 px (casa-home-screen, D5)
                        property int mediaComponentHeight: page.isRoomPage ? 162
                                                         : (hasMediaComponent ? 420 : 180)

                        onHasMediaComponentChanged: {
                            Qt.callLater(function() {
                                activityList.forceLayout();
                                if (activityListItem._isCurrentItem) {
                                    headerContainer.reCalculateHeaderHeight();
                                }
                            });
                        }

                        function syncMediaComponentState() {
                            hasMediaComponent = mediaComponentEntity
                                                && mediaComponentEntity.type === EntityTypes.Media_player
                                                && (page.isRoomPage || mediaComponentEntity.mediaImage !== "");
                        }

                        function findButtonMap(entity, buttonName) {
                            const buttonMap = entity.buttonMapping.find(buttonMap => buttonMap.button === buttonName);
                            return buttonMap ? buttonMap["short_press"] : undefined;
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
                        }

                        onMediaComponentEntityChanged: {
                            touchSlider.entityObj = mediaComponentEntity;
                            syncMediaComponentState();
                        }

                        Connections {
                            target: mediaComponentEntity
                            ignoreUnknownSignals: true

                            function onMediaImageChanged() {
                                activityListItem.syncMediaComponentState();
                            }
                        }

                        Component.onCompleted: {
                            entity = EntityController.get(pageItemId);
                            activityMediaComponent.entityId = pageItemId;

                            if (entity.type === EntityTypes.Activity) {
                                if (!entity.sliderConfig.enabled) {
                                    touchSlider.active = false;
                                }

                                if (entity.sliderConfig.entityId !== "default") {
                                    mediaComponentEntity = EntityController.get(entity.sliderConfig.entityId);
                                    activityMediaComponent.entityId = entity.sliderConfig.entityId;
                                    if (entity.sliderConfig.enabled) {
                                        // "default" is resolved by TouchSlider based on the target entity's type
                                        touchSlider.feature = entity.sliderConfig.entityFeature;
                                    }
                                    syncMediaComponentState();
                                    return;
                                }

                                // default is the first media_player widget
                                const activityPages = entity.ui.pages;

                                for (const activityPage of activityPages) {
                                    const pageItems = activityPage.items;

                                    for (const item of pageItems) {
                                        if (item.type === "media_player") {

                                            const itemMediaPlayerId = item.media_player_id;

                                            mediaComponentEntity = EntityController.get(itemMediaPlayerId);
                                            activityMediaComponent.entityId = itemMediaPlayerId;
                                            syncMediaComponentState();
                                            break;
                                        }
                                    }
                                }
                            } else if (entity.type === EntityTypes.Media_player) {
                                mediaComponentEntity = entity;
                                syncMediaComponentState();
                            }
                        }

                        onClicked: {
                            loadSecondContainer(EntityController.screenUrl(entity), { "entityId": entity.id, "entityObj": entity });
                        }

                        Components.TouchSlider {
                            id: touchSlider
                            entityObj: mediaComponentEntity
                            active: activityListItem._touchSliderActive //!isSecondContainerLoaded && page._isCurrentItem && activityListItem._isCurrentItem
                            parent: Overlay.overlay
                        }

                        // TODO: map buttons to activity button mapping if exists

                        Components.ButtonNavigation {
                            id: headerButtonNavigation
                            overrideActive: page._isCurrentItem && activityListItem._isCurrentItem && ui.inputController.activeItem == mainContainerRoot
                            defaultConfig: {
                                "VOLUME_UP": {
                                    "pressed": function() {
                                        if (mainContainerBlockingMouseArea.enabled) {
                                            mainContainerRoot.closeMenu();
                                            return;
                                        }

                                        if (entity.type === EntityTypes.Activity) {
                                            const mapping = findButtonMap(entity, "VOLUME_UP");
                                            if (mapping) {
                                                triggerCommand(mapping.entity_id, mapping.cmd_id, mapping.params);
                                            }
                                        } else if (entity.type === EntityTypes.Media_player) {
                                            mediaComponentEntity.volumeUp();
                                            volume.start(mediaComponentEntity);
                                        }
                                    }
                                },
                                "VOLUME_DOWN": {
                                    "pressed": function() {
                                        if (mainContainerBlockingMouseArea.enabled) {
                                            mainContainerRoot.closeMenu();
                                            return;
                                        }

                                        if (entity.type === EntityTypes.Activity) {
                                            const mapping = findButtonMap(entity, "VOLUME_DOWN");
                                            if (mapping) {
                                                triggerCommand(mapping.entity_id, mapping.cmd_id, mapping.params);
                                            }
                                        } else if (entity.type === EntityTypes.Media_player) {
                                            mediaComponentEntity.volumeDown();
                                            volume.start(mediaComponentEntity, false);
                                        }
                                    }
                                },
                                "MUTE": {
                                    "pressed": function() {
                                        if (mainContainerBlockingMouseArea.enabled) {
                                            mainContainerRoot.closeMenu();
                                            return;
                                        }

                                        if (entity.type === EntityTypes.Activity) {
                                            const mapping = findButtonMap(entity, "MUTE");
                                            if (mapping) {
                                                triggerCommand(mapping.entity_id, mapping.cmd_id, mapping.params);
                                            }
                                        } else if (entity.type === EntityTypes.Media_player) {
                                            mediaComponentEntity.muteToggle();
                                        }
                                    }
                                },
                                "PLAY": {
                                    "pressed": function() {
                                        if (mainContainerBlockingMouseArea.enabled) {
                                            mainContainerRoot.closeMenu();
                                            return;
                                        }

                                        if (entity.type === EntityTypes.Activity) {
                                            const mapping = findButtonMap(entity, "PLAY");
                                            if (mapping) {
                                                triggerCommand(mapping.entity_id, mapping.cmd_id, mapping.params);
                                            }
                                        } else if (entity.type === EntityTypes.Media_player) {
                                            mediaComponentEntity.playPause();
                                        }
                                    }
                                },
                                "PREV": {
                                    "pressed": function() {
                                        if (mainContainerBlockingMouseArea.enabled) {
                                            mainContainerRoot.closeMenu();
                                            return;
                                        }

                                        if (entity.type === EntityTypes.Activity) {
                                            const mapping = findButtonMap(entity, "PREV");
                                            if (mapping) {
                                                triggerCommand(mapping.entity_id, mapping.cmd_id, mapping.params);
                                            }
                                        } else if (entity.type === EntityTypes.Media_player) {
                                            mediaComponentEntity.previous();
                                        }
                                    }
                                },
                                "NEXT": {
                                    "pressed": function() {
                                        if (mainContainerBlockingMouseArea.enabled) {
                                            mainContainerRoot.closeMenu();
                                            return;
                                        }

                                        if (entity.type === EntityTypes.Activity) {
                                            const mapping = findButtonMap(entity, "NEXT");
                                            if (mapping) {
                                                triggerCommand(mapping.entity_id, mapping.cmd_id, mapping.params);
                                            }
                                        } else if (entity.type === EntityTypes.Media_player) {
                                            mediaComponentEntity.next();
                                        }
                                    }
                                },
                                "POWER": {
                                    // menu: the popup that shows the "Turn off" menu, the main screen's when not given;
                                    // the fullscreen web view on top of the main screen passes its own (Webview.qml)
                                    "pressed": function(menu) {
                                        if (mainContainerBlockingMouseArea.enabled) {
                                            mainContainerRoot.closeMenu();
                                            return;
                                        }

                                        if (EntityController.activities.length === 0) {
                                            return;
                                        }

                                        const turnOffMenu = menu ? menu : popupMenu;
                                        turnOffMenu.title = qsTr("Turn off");
                                        let menuItems = [];

                                        for (let i = 0; i<EntityController.activities.length; i++) {
                                            const e = EntityController.activities[i];

                                            const entityObj = EntityController.get(e);

                                            if (entityObj.hasFeature(MediaPlayerFeatures.On_off) || entityObj.type == EntityTypes.Activity) {
                                                menuItems.push({
                                                                   title: entityObj.name,
                                                                   icon: entityObj.icon,
                                                                   callback: function() {
                                                                       if (entityObj.type == EntityTypes.Activity) {
                                                                           checkActivityReadiness(entityObj, false, function(activityObj) {
                                                                               activityObj.turnOff();
                                                                           });
                                                                       } else {
                                                                           entityObj.turnOff();
                                                                       }
                                                                   }
                                                               });
                                            }
                                        }

                                        if (EntityController.activities.length > 1) {
                                            menuItems.push({
                                                               title: qsTr("Turn off all"),
                                                               icon: "uc:power-off",
                                                               callback: function() {
                                                                   for (let i = 0; i<EntityController.activities.length; i++) {
                                                                       const eObj = EntityController.get(EntityController.activities[i]);

                                                                       if (eObj.type == EntityTypes.Activity) {
                                                                           checkActivityReadiness(eObj, false, function(activityObj) {
                                                                               activityObj.turnOff();
                                                                           });
                                                                       } else {
                                                                           eObj.turnOff();
                                                                       }
                                                                   }
                                                               }
                                                           });
                                        }

                                        turnOffMenu.menuItems = menuItems;
                                        turnOffMenu.open();
                                    }
                                }
                            }
                        }

                        Column {
                            width: parent.width
                            anchors.top: parent.top
                            spacing: 10

                            Text {
                                width: parent.width
                                visible: !page.isRoomPage  // SPIKE 8: the compact card says this itself
                                height: visible ? implicitHeight : 0
                                color: colors.textSecondary
                                text: {
                                    //: Used to show the entity state: %1 is the entity name, %2 is the state
                                    return qsTr("%1 is %2").arg(entity.name).arg(entity.stateAsString.toLowerCase());
                                }
                                elide: Text.ElideRight
                                maximumLineCount: 1
                                horizontalAlignment: Text.AlignHCenter
                                font: fonts.help()
                            }

                            Item {
                                width: parent.width - 40
                                height: activityListItem.mediaComponentHeight
                                x: 20

                                Rectangle {
                                    id: entityIcon
                                    width: 180
                                    height: 180
                                    color: colors.dark
                                    radius: 8
                                    visible: !activityListItem.hasMediaComponent && !page.isRoomPage
                                    anchors { top: parent.top; horizontalCenter: parent.horizontalCenter }

                                    Components.Icon {
                                        anchors.fill: parent
                                        icon: entity.icon ? entity.icon : ""
                                        size: 90
                                        color: colors.offwhite
                                    }
                                }

                                ActivityComponents.MediaComponent {
                                    id: activityMediaComponent
                                    width: parent.width
                                    height: parent.height
                                    // artwork on the left with the title beside it, which is what the component draws
                                    // by itself below 260 px
                                    isComponentHorizontal: false
                                    visible: activityListItem.hasMediaComponent && !page.isRoomPage
                                    anchors { top: parent.top; horizontalCenter: parent.horizontalCenter }

                                    Component.onCompleted: {
                                        mediaImage.shrinkHeight = true;
                                    }
                                }

                                // SPIKE 8: the home page's card. MediaComponent cannot do this job:
                                // its mediaInfoHeight reserves room for a progress bar AND transport
                                // controls (MediaComponent.qml:50), so below about 260 px it gives up
                                // and draws the artwork alone - which is why this card came out as an
                                // empty square. This one is the canvas design: the artwork, the
                                // player's name faint above, then the title and whoever it is by.
                                Column {
                                    visible: page.isRoomPage
                                    anchors { fill: parent; leftMargin: 8; rightMargin: 8 }
                                    // air between the artist line and the times, so the progress row
                                    // reads as its own thing rather than a fourth line of the text
                                    spacing: 18

                                  Row {
                                    width: parent.width
                                    height: 104
                                    spacing: 16

                                    Item {
                                        width: 104; height: 104

                                        MediaPlayerComponents.ImageLoader {
                                            id: artImage
                                            anchors.fill: parent
                                            aspectFit: true
                                            alignCentered: true
                                            scale: 1
                                            url: mediaComponentEntity && mediaComponentEntity.mediaImage
                                                 ? mediaComponentEntity.mediaImage : ""

                                            Behavior on scale {
                                                NumberAnimation { easing.type: Easing.OutExpo; duration: 300 }
                                            }
                                        }

                                        // stands in for artwork the player does not give
                                        Components.Icon {
                                            anchors.fill: parent
                                            visible: !mediaComponentEntity || mediaComponentEntity.mediaImage === ""
                                            icon: entity.icon ? entity.icon : ""
                                            size: 48
                                            color: colors.offwhite
                                        }

                                        // SPIKE 14: the app's own pause flourish (MediaComponent.qml:118) - the glyph
                                        // fades in over the artwork, swells and fades out again. Copied, at the size
                                        // this artwork is rather than the hero's 200.
                                        Components.Icon {
                                            id: artIcon
                                            anchors.centerIn: parent
                                            opacity: 0
                                            scale: 0.5
                                            size: 56
                                            color: colors.offwhite

                                            SequentialAnimation {
                                                id: artIconAnimation
                                                running: false

                                                PropertyAnimation {
                                                    target: artIcon; property: "icon"; duration: 0
                                                    to: mediaComponentEntity
                                                        && mediaComponentEntity.state === MediaPlayerStates.Playing
                                                        ? "uc:pause" : "uc:play"
                                                }
                                                PropertyAnimation {
                                                    target: artIcon; property: "scale"; to: 1
                                                    easing.type: Easing.OutExpo; duration: 300
                                                }
                                                ParallelAnimation {
                                                    PropertyAnimation {
                                                        target: artIcon; property: "scale"; to: 1
                                                        easing.type: Easing.OutExpo; duration: 300
                                                    }
                                                    PropertyAnimation {
                                                        target: artIcon; property: "opacity"; to: 1
                                                        easing.type: Easing.OutExpo; duration: 300
                                                    }
                                                }
                                                ParallelAnimation {
                                                    PropertyAnimation {
                                                        target: artIcon; property: "scale"; to: 1.5
                                                        easing.type: Easing.OutExpo; duration: 300
                                                    }
                                                    PropertyAnimation {
                                                        target: artIcon; property: "opacity"; to: 0
                                                        easing.type: Easing.OutExpo; duration: 300
                                                    }
                                                }
                                                PropertyAnimation { target: artIcon; property: "scale"; to: 0.5; duration: 0 }
                                            }
                                        }

                                        // A tap on the artwork pauses and plays. It sits over the delegate's own mouse
                                        // area, which opens the player's screen, so the artwork is the one part of the
                                        // block that does not open it.
                                        MouseArea {
                                            anchors.fill: parent
                                            enabled: !!mediaComponentEntity

                                            onClicked: {
                                                Haptic.play(Haptic.Click);
                                                mediaComponentEntity.playPause();
                                                artIconAnimation.start();
                                            }
                                        }

                                        // paused artwork sits back a little, as it does on the player's own screen
                                        Connections {
                                            target: mediaComponentEntity
                                            ignoreUnknownSignals: true

                                            function onStateChanged() {
                                                artImage.scale = mediaComponentEntity.state === MediaPlayerStates.Playing ? 1 : 0.85;
                                            }
                                        }
                                    }

                                    Column {
                                        width: parent.width - 104 - parent.spacing
                                        height: 104
                                        spacing: 2

                                        Text {
                                            width: parent.width
                                            color: colors.textSecondary
                                            text: entity.name
                                            elide: Text.ElideRight; maximumLineCount: 1
                                            font: fonts.caption()
                                        }

                                        Text {
                                            width: parent.width
                                            color: colors.textPrimary
                                            text: mediaComponentEntity && mediaComponentEntity.mediaTitle
                                                  ? mediaComponentEntity.mediaTitle : entity.stateAsString
                                            elide: Text.ElideRight; maximumLineCount: 1
                                            font: fonts.label()
                                        }

                                        Text {
                                            width: parent.width
                                            color: colors.textSecondary
                                            visible: text !== ""
                                            text: mediaComponentEntity && mediaComponentEntity.mediaArtist
                                                  ? mediaComponentEntity.mediaArtist : ""
                                            elide: Text.ElideRight; maximumLineCount: 1
                                            font: fonts.help()
                                        }

                                    }
                                  }

                                    // SPIKE 12: the app's own progress row (MediaComponent.qml:278),
                                    // copied rather than reinvented: the time elapsed on the left, the
                                    // time left on the right as a negative, and the slider under both.
                                    // It runs the full width, under the artwork as well as the words.
                                    // Its visibility is the stock condition too - a player that cannot
                                    // report a position has no business drawing a bar.
                                    Item {
                                        width: parent.width
                                        height: positionText.height + progressSlider.height + 2
                                        // The stock row also requires the Media_duration and
                                        // Media_position FEATURES, because it offers seeking. This one
                                        // does not seek, so what matters is whether there is a duration
                                        // to draw: a player can report one without declaring the feature.
                                        visible: mediaComponentEntity && mediaComponentEntity.mediaDuration > 0

                                        Text {
                                            id: positionText
                                            anchors { top: parent.top; left: parent.left }
                                            text: activityMediaComponent.formatTime(mediaComponentEntity.mediaPosition)
                                            color: colors.offwhite
                                            font: fonts.secondaryFont(22)
                                        }

                                        Text {
                                            anchors { top: parent.top; right: parent.right }
                                            text: "-" + activityMediaComponent.formatTime(
                                                      mediaComponentEntity.mediaDuration
                                                      - mediaComponentEntity.mediaPosition)
                                            color: colors.offwhite
                                            font: fonts.secondaryFont(22)
                                        }

                                        // A plain bar rather than the stock row's Slider: that one
                                        // carries a grip, which offers a seek this block does not do.
                                        Rectangle {
                                            id: progressSlider
                                            anchors { top: positionText.bottom; topMargin: 4
                                                      left: parent.left; right: parent.right }
                                            height: 8
                                            radius: height / 2
                                            color: colors.dark

                                            Rectangle {
                                                height: parent.height
                                                radius: parent.radius
                                                color: colors.offwhite
                                                width: parent.width * Math.max(0, Math.min(1,
                                                       mediaComponentEntity.mediaPosition
                                                       / mediaComponentEntity.mediaDuration))

                                                Behavior on width {
                                                    NumberAnimation { duration: 400; easing.type: Easing.OutCubic }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 10
                    Layout.topMargin: 10
                    Layout.bottomMargin: 10
                    visible: activityList.count > 1 && Config.enableActivityBar

                    PageIndicator {
                        anchors.horizontalCenter: parent.horizontalCenter

                        currentIndex: activityList.currentIndex
                        count: activityList.count
                        padding: 0

                        delegate: Component {
                            Rectangle {
                                width: 10; height: 10
                                radius: 5
                                color: colors.offwhite
                                opacity: index === activityList.currentIndex ? 1 : 0.6
                            }
                        }
                    }
                }
            }

            // ===== SPIKE: casa's depth clock, one scene =====
            // Three pictures of the same frame, as casa makes them (casa-v3-scenes.js): the photo behind, a frosted
            // copy the digits are filled with, and the foreground cut out and drawn OVER the digits so the skyline
            // overlaps them. The clock is positioned here rather than in the ColumnLayout because the glass has to be
            // aligned to the same frame as the photo for the digits to show the right part of it.
            Item {
                id: depthClock
                anchors { left: parent.left; right: parent.right; top: parent.top }
                height: 331  // SPIKE 4: same box as the photo, so the cut-out stays registered to it
                visible: page.largeClockShown

                // What the digits are filled with. NOT the photo: filled from the picture behind them,
                // at the same position and scale, the digits match their background exactly and
                // disappear. casa's frosted copy is blurred and lifted for that reason, not because
                // anyone can tell it is a photograph - at 480 px nobody can. So a gradient, which is
                // the one thing here that costs no file at all.
                Rectangle {
                    id: clockGlass
                    anchors.fill: parent
                    visible: false
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: colors.white }
                        GradientStop { position: 0.55; color: colors.offwhite }
                        GradientStop { position: 1.0; color: colors.white }
                    }
                }

                // the shape of the fill: the digits where they sit in this frame
                Item {
                    id: clockShape
                    anchors.fill: parent
                    visible: false

                    // SPIKE 6: casa's rolling clock (casa-v3.js, _rollDigits). Only the characters that
                    // changed move: the old one lifts 0.3 em and fades over 420 ms, the new one rises from
                    // the same distance below over 640 ms after a 120 ms delay. Every digit is given the
                    // width of a "0" so the time does not jiggle as it ticks, which is casa's rule too.
                    TextMetrics { id: digitWidth; font: fonts.display(150); text: "0" }
                    TextMetrics { id: colonWidth; font: fonts.display(150); text: ":" }

                    Row {
                        id: clockRow
                        anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: 4 }  // SPIKE 16
                        height: 200

                        Repeater {
                            model: ui.largeClockText.length

                            delegate: Item {
                                id: cell
                                width: value === ":" ? colonWidth.width : digitWidth.width
                                height: clockRow.height
                                clip: false

                                readonly property string value: ui.largeClockText.charAt(index)
                                property string previous: ""
                                readonly property real lift: 150 * 0.3

                                Text {
                                    id: leaving
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: parent.width; height: parent.height
                                    opacity: 0
                                    color: colors.white
                                    verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignHCenter
                                    font: fonts.display(150)
                                }

                                Text {
                                    id: arriving
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: parent.width; height: parent.height
                                    color: colors.white
                                    text: cell.value
                                    verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignHCenter
                                    font: fonts.display(150)
                                }

                                onValueChanged: {
                                    // the first value is not a change, and a character that stayed the same
                                    // must not move - that is the whole point of rolling only what ticked
                                    if (cell.previous === "" || cell.previous === cell.value) {
                                        cell.previous = cell.value;
                                        return;
                                    }

                                    leaving.text = cell.previous;
                                    cell.previous = cell.value;
                                    roll.restart();
                                }

                                ParallelAnimation {
                                    id: roll

                                    ParallelAnimation {
                                        NumberAnimation {
                                            target: leaving; property: "y"; from: 0; to: -cell.lift
                                            duration: 420
                                            easing.type: Easing.Bezier
                                            easing.bezierCurve: [0.5, 0, 0.75, 0, 1, 1]
                                        }
                                        NumberAnimation {
                                            target: leaving; property: "opacity"; from: 1; to: 0
                                            duration: 420
                                            easing.type: Easing.Bezier
                                            easing.bezierCurve: [0.5, 0, 0.75, 0, 1, 1]
                                        }
                                    }

                                    SequentialAnimation {
                                        PauseAnimation { duration: 120 }
                                        ParallelAnimation {
                                            NumberAnimation {
                                                target: arriving; property: "y"; from: cell.lift; to: 0
                                                duration: 640
                                                easing.type: Easing.Bezier
                                                easing.bezierCurve: [0.2, 0.8, 0.2, 1, 1, 1]
                                            }
                                            NumberAnimation {
                                                target: arriving; property: "opacity"; from: 0; to: 1
                                                duration: 640
                                                easing.type: Easing.Bezier
                                                easing.bezierCurve: [0.2, 0.8, 0.2, 1, 1, 1]
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                // Only where the sky is pale enough to swallow a light clock. casa's threshold, on our
                // own measurement of the cropped band.
                DropShadow {
                    anchors.fill: parent
                    source: clockShape
                    visible: page.darkChromeOverSky
                    color: colors.black
                    radius: 24
                    samples: 49
                    verticalOffset: 2
                    opacity: 0.65
                }

                OpacityMask {
                    anchors.fill: parent
                    source: clockGlass
                    maskSource: clockShape
                }

                // the skyline, over the digits - same box as the photo, overscan included
                Image {
                    anchors { left: parent.left; right: parent.right; top: parent.top; topMargin: -56 }
                    height: 387
                    source: ui.sceneDir + "/scene-" + page.sceneId + "-fg.png"
                    fillMode: Image.PreserveAspectCrop
                }

                // SPIKE 21: the fade, and it has to be HERE - the last thing drawn. Five attempts put
                // it on the background photo, inside the Image and outside it, as a LinearGradient
                // and as a Rectangle, once forced solid black end to end; none of them changed
                // anything on screen. The reason is that this cut-out is painted over the whole
                // picture afterwards, so whatever was behind it never showed. On a city scene the
                // cut-out IS most of the picture, which is why it looked like nothing faded at all.
                //
                // Black by the time the page's content starts, so nothing begins on a picture. This
                // box starts 56 px above the panel, hence the + 56.
                Rectangle {
                    anchors { left: parent.left; right: parent.right; top: parent.top; topMargin: -56 }
                    height: 387

                    gradient: Gradient {
                        GradientStop { position: 0.0; color: colors.transparent }
                        GradientStop {
                            // Starts later and runs longer: the ramp now finishes 80 px BELOW where
                            // the page's content begins rather than exactly at it, which is what
                            // buys the later start without shortening the fade.
                            position: Math.max(0, Math.min(1, (page.blockTop + 136
                                                               - (page.cardShown ? 200 : 170)) / 387))
                            color: colors.transparent
                        }
                        GradientStop {
                            position: Math.min(1, (page.blockTop + 136) / 387)
                            color: colors.black
                        }
                        GradientStop { position: 1.0; color: colors.black }
                    }
                }
            }
        }
    }

    Item {
        anchors.fill: parent
        visible: visualModel.count === 0 && !ui.editMode

        Text {
            color: colors.textSecondary
            //: Web configurator is the name of the application, does not need translation
            text: qsTr("Press and hold the Home button or use the Web Configurator to configure the page")
            width: parent.width - 40
            wrapMode: Text.WordWrap
            verticalAlignment: Text.AlignVCenter; horizontalAlignment: Text.AlignHCenter
            anchors.centerIn: parent
            font: fonts.help()
        }
    }

    Component {
        id: listItem

        MouseArea {
            id: dragArea
            width: delegate.item ? delegate.item.width : delegate.width
            height: delegate.item ? delegate.item.height : delegate.height
            enabled: ui.editMode
            pressAndHoldInterval: 100
            anchors.horizontalCenter: parent ? parent.horizontalCenter : undefined

            property alias dragArea: dragArea
            property alias delegate: delegate
            property alias delegateItem: delegate.item
            property bool isCurrentItem: ListView.isCurrentItem
            property bool held: false
            property int toVal: 0
            property string itemId: pageItemId

            // the tile's own fill marks the selection; the ring marks the tile while it is held for reordering,
            // the one element that shows both (docs/design-system.md section 6, Q-5)
            Components.Selectable {
                z: 3000
                selected: dragArea.isCurrentItem && ui.editMode && page.heldIndex === index
            }

            drag.target: held ? delegate : undefined
            drag.axis: Drag.YAxis

            onPressAndHold:  {
                page.interactive = false;

                if (!held) {
                    Haptic.play(Haptic.Click);
                    held = true;

                    if (delegate.item.groupObj) {
                        delegate.item.close();
                    }
                }
            }

            onReleased: {
                page.interactive = true;

                if (held) {
                    Haptic.play(Haptic.Click);
                    held = false;
                }
            }

            property int scrollEdgeSize: 200
            property int scrollingDirection: 0

            SmoothedAnimation {
                id: upAnimation
                target: page
                property: "contentY"
                to: -100
                running: scrollingDirection == -1
                duration: 500
            }

            SmoothedAnimation {
                id: downAnimation
                target: page
                property: "contentY"
                to: page.contentHeight - 130 - page.height
                running: scrollingDirection == 1
                duration: 500
            }

            states: [
                State {
                    when: dragArea.drag.active
                    name: "dragging"

                    PropertyChanges {
                        target: dragArea
                        scrollingDirection: {
                            var yCoord = page.mapFromItem(dragArea, dragArea.mouseY, 0).y;

                            if (yCoord < scrollEdgeSize) {
                                -1;
                            } else if (yCoord > page.height - 130 - scrollEdgeSize) {
                                1;
                            } else {
                                0;
                            }
                        }
                    }
                }
            ]

            Loader {
                id: delegate
                asynchronous: true
                enabled: !ui.editMode

                property bool isCurrentItem: parent.isCurrentItem
                property bool editMode: ui.editMode

                Drag.active: dragArea.held
                Drag.source: dragArea
                Drag.hotSpot.x: width / 2
                Drag.hotSpot.y: height / 2

                states: State {
                    when: dragArea.held
                    ParentChange { target: delegate; parent: page }
                }

                onEditModeChanged: {
                    if (!editMode) {
                        delegate.x = 0;
                    }
                }

                Component.onCompleted: {
                    if (pageItemType === 0) {
                        this.setSource("qrc:/components/entities/Base.qml", { "entityId": pageItemId });
                    } else {
                        this.setSource("qrc:/components/group/Base.qml", { "groupId": pageItemId });
                    }
                }

                Behavior on x {
                    NumberAnimation { easing.type: Easing.OutExpo; duration: 300 }
                }

                Components.Icon {
                    id: moveIcon
                    z: delegate.item ? delegate.item.z + 100 : 100
                    color: colors.light
                    opacity: delegate.editMode ? 1 : 0
                    icon: "uc:bars"
                    anchors { right: delegate.right; rightMargin: 20; top: delegate.top; topMargin: 35 }
                    size: 80

                    Behavior on opacity {
                        OpacityAnimator { duration: 300 }
                    }
                }
            }

            DropArea {
                anchors.fill: parent

                onEntered: {
                    dragArea.toVal = dragArea.DelegateModel.itemsIndex;
                    pageItems.swapData(drag.source.DelegateModel.itemsIndex, dragArea.toVal);

                }
            }
        }
    }
}

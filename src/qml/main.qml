// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.VirtualKeyboard 2.3
import QtQuick.VirtualKeyboard.Settings 2.3
import QtQuick.Window 2.2

import Haptic 1.0
import HwInfo 1.0
import Config 1.0
import Battery 1.0
import Power 1.0
import Power.Modes 1.0
import SoundEffects 1.0
import SoftwareUpdate 1.0
import Entity.Controller 1.0
import WebView.Controller 1.0

import "qrc:/components" as Components
import "qrc:/settings/softwareupdate" as Softwareupdate
import "qrc:/components/entities/activity" as ActivityComponents

ApplicationWindow {
    id: applicationWindow
    objectName : "applicationWindow"
    title: "Remote Two simulator"
    // hidden while the display is off, so that nothing is rendered (on a remote only)
    visible: Power.windowShown

    minimumWidth: ui.width * ui.ratio
    maximumWidth: minimumWidth
    minimumHeight: ui.height * ui.ratio
    maximumHeight: minimumHeight
    color: colors.black

    Window {
        id: buttonSimulator
        visible: !ui.showRegulatoryInfo
        title: "Button simulator"
        color: colors.black
        // Without this the simulator window takes the window manager focus, the main window never
        // gets an active focus item, and every key-navigated settings page appears dead on the
        // desktop simulator even though it works on the device (which has no second window).
        flags: Qt.Window | Qt.WindowDoesNotAcceptFocus
        minimumWidth: ui.width * ui.ratio
        maximumWidth: minimumWidth
        minimumHeight: ui.width * ui.ratio * 0.95
        maximumHeight: minimumHeight
        x: applicationWindow.height + buttonSimulator.height > Screen.desktopAvailableHeight ? applicationWindow.x+applicationWindow.width : applicationWindow.x
        y: applicationWindow.height + buttonSimulator.height > Screen.desktopAvailableHeight ? applicationWindow.y : applicationWindow.y + applicationWindow.height + 60

        Loader {
            anchors.fill: parent
            source: "qrc:/button-simulator/Buttons.qml"
            active: buttonSimulator.visible
        }
    }

    function loadSecondContainer(source, parameters = {}, openAfterLoad = true) {
        // an entity without a detail screen: EntityController.screenUrl() returns an empty URL
        if (String(source) === "") {
            return;
        }

        if (!containerSecond.loader.active) {
            console.info("Loading second container", source, parameters.entityId ? parameters.entityId : "");
            containerSecond.loader.openAfterLoad = openAfterLoad;
            containerSecond.loader.active = true;
            containerSecond.loader.setSource(source, parameters);
        }
    }

    function loadActivityToSecondContainer(entityObj) {
        ui.setTimeOut(1000, () => {
                          loadSecondContainer(EntityController.screenUrl(entityObj), { "entityId": entityObj.id, "entityObj": entityObj });
                      });
    }

    property bool isSecondContainerLoaded: containerSecond.loader.source != ""

    /**
      Drops whatever the second and third containers are showing, without playing their close
      animations. Used when a screen has to be replaced by something else right away.
      */
    function unloadSecondAndThirdContainer() {
        if (containerSecond.loader.active || containerThird.loaderThird.active) {
            console.info("Dropping the open screens", containerSecond.loader.source, containerThird.loaderThird.source);
        }

        if (containerThird.loaderThird.active) {
            containerThird.close();
            containerThird.loaderThird.source = "";
            containerThird.loaderThird.active = false;
        }

        if (containerSecond.loader.active) {
            containerSecond.close();
            containerSecond.loader.source = "";
            containerSecond.loader.active = false;
            root.isActivityOpen = false;
        }

        // A screen on top moves the second container out of view (containerSecondHideAnimation), and only its closing
        // moves it back. A dropped screen does not close: the next screen would open out of view, a black screen.
        containerSecondHideAnimation.complete();
        containerSecondShowAnimation.complete();
        if (containerSecond.x !== 0 || containerSecond.scale !== 1) {
            console.info("Second container moved back into view");
            containerSecond.x = 0;
            containerSecond.scale = 1;
        }
    }

    /**
      Brings up an activity screen on top of everything else, replacing the currently open screens.
      */
    function openActivity(entityObj) {
        // already showing this activity and nothing on top of it: leave it alone
        if (containerSecond.loader.item && containerSecond.loader.item.entityId === entityObj.id
                && !containerThird.loaderThird.active) {
            return;
        }

        unloadSecondAndThirdContainer();
        loadSecondContainer(EntityController.screenUrl(entityObj), { "entityId": entityObj.id, "entityObj": entityObj });
    }

    function loadThirdContainer(source, parameters = {}, openAfterLoad = true) {
        // an entity without a detail screen: EntityController.screenUrl() returns an empty URL
        if (String(source) === "") {
            return;
        }

        if (!containerThird.loaderThird.active) {
            console.info("Loading third container", source, parameters.entityId ? parameters.entityId : "",
                         "on top of", containerSecond.loader.source);
            containerThird.loaderThird.openAfterLoad = openAfterLoad;
            containerThird.loaderThird.active = true;
            containerThird.loaderThird.setSource(source, parameters);
        }
    }

    // A web view the `open` command asked for while it cannot be shown yet: an activity's loading screen is up (open is
    // a step of its sequence), or the screen it goes on top of is still loading. Opened once that is done.
    property string pendingWebViewId: ""

    /**
      Shows a web view entity fullscreen on top of the current screen (core-api entity_webview.md "Open"): a tap on its
      tile or on a web view widget that is not interactive, or the `open` command (WebViewController.openRequested).
      Closing it returns to that screen. An open fullscreen web view stays as it is for the same web view, another
      web view replaces its page.
      */
    function openWebView(entityId) {
        const entityObj = EntityController.get(entityId);

        if (!entityObj) {
            console.warn("Cannot open an unknown web view:", entityId);
            return;
        }

        if (ui.isOnboarding) {
            console.warn("No web view during the onboarding:", entityId);
            return;
        }

        if (activityLoading.visible || containerSecond.loader.status === Loader.Loading
                || containerThird.loaderThird.status === Loader.Loading) {
            applicationWindow.pendingWebViewId = entityId;
            return;
        }
        applicationWindow.pendingWebViewId = "";

        for (const screen of [containerThird.loaderThird.item, containerSecond.loader.item]) {
            if (screen && screen.isWebViewScreen === true) {
                screen.showEntity(entityObj);
                return;
            }
        }

        const source = EntityController.screenUrl(entityObj);
        if (!containerSecond.loader.active) {
            loadSecondContainer(source, { "entityId": entityObj.id, "entityObj": entityObj });
        } else if (!containerThird.loaderThird.active) {
            // on top of the screen that is open, whose button mapping the other buttons keep
            loadThirdContainer(source, { "entityId": entityObj.id, "entityObj": entityObj,
                                         "underlyingScreen": containerSecond.loader.item });
        } else {
            // an entity of the activity is open on top of it (its menu): that screen closes first, the web view
            // follows once the container is free (loaderThird's onActiveChanged)
            applicationWindow.pendingWebViewId = entityId;
            if (containerThird.loaderThird.item) {
                containerThird.loaderThird.item.close();
            }
        }
    }

    function openPendingWebView() {
        if (applicationWindow.pendingWebViewId !== "") {
            openWebView(applicationWindow.pendingWebViewId);
        }
    }

    /**
      HOME on a fullscreen web view on top of another screen closes that screen as well (Webview.qml goHome()). A
      screen with a close() of its own closes as on BACK; the others (the rename dialogs, the profile switcher) are
      dropped the way a closed screen is.
      */
    function closeScreenBelowWebView() {
        const screen = containerSecond.loader.item;

        if (!screen) {
            return;
        }

        if (typeof screen.close === "function") {
            screen.close();
            return;
        }

        console.info("Dropping the screen below the web view:", containerSecond.loader.source);
        keyboard.hide();
        containerSecond.loader.source = "";
        containerSecond.loader.active = false;
        containerSecond.close();
        root.isActivityOpen = false;
    }

    Connections {
        target: WebViewController

        function onOpenRequested(entityId) {
            applicationWindow.openWebView(entityId);
        }
    }

    function connectSignalSlot(sig, slot) {
        let slotConn = (...args) => {
            slot(...args);
            sig.disconnect(slotConn);
        }
        sig.connect(slotConn)
    }

    // Runs the readiness check of a sequence command in the core and calls callback(summary).
    //
    // summary is null when the check could not be made at all - no connection to the core, a core that does not
    // know the request, an error or an answer that takes too long: the check tells the user what is wrong, it
    // never decides whether the command may run.
    function requestSequenceReadiness(entityId, cmdId, callback) {
        const checkId = EntityController.checkSequenceReadiness(entityId, cmdId);

        if (checkId < 0) {
            callback(null);
            return;
        }

        function handler(id, result) {
            // several checks can be in flight at once, e.g. when turning off every activity at once
            if (id !== checkId) {
                return;
            }

            EntityController.sequenceReadinessResult.disconnect(handler);
            callback(result.supported ? result : null);
        }

        EntityController.sequenceReadinessResult.connect(handler);
    }

    // keyed by activity id and direction: the readiness check of a sequence that is already waiting
    property var activityReadinessWaits: ({})

    // Runs the readiness check of an activity and calls proceed(activityObj) once its sequence may run.
    //
    // A wakeup brings the integrations back one by one and the core reports it only once it is through, so
    // an activity started by the very button press that woke the remote regularly finds all of its devices
    // still disconnected. The sequence waits for them for as long as the resume window configured under
    // Power lasts - the same budget EntityController gives a single entity command - and only asks the user
    // whether to proceed anyway once that budget is spent.
    function checkActivityReadiness(activityObj, onSequence, proceed) {
        if (!activityObj) {
            return;
        }

        const activityId = activityObj.id;
        const cmdId = onSequence ? "activity.on" : "activity.off";
        const key = activityId + (onSequence ? ".on" : ".off");

        // a second press while the first one is still waiting would wait on its own and run the sequence
        // one more time once the devices are back
        if (applicationWindow.activityReadinessWaits[key]) {
            return;
        }

        // Eligibility is sampled once, when the sequence is requested: the wait exists for the devices that
        // a wakeup took away, not for the ones that are down for good.
        const waitForDevices = EntityController.resumePending;
        // provisional as long as the remote is still waking up, extended below once the window opens
        let deadline = Date.now() + EntityController.resumeTimeout;
        let windowSeen = EntityController.resumeWindow;

        function step() {
            const obj = EntityController.get(activityId);

            if (!obj) {
                // the activity is gone, there is nothing left to start
                delete applicationWindow.activityReadinessWaits[key];
                return;
            }

            // nothing is waking up and the user turned the check off for this activity: don't spend a request
            // on a report that would not be shown
            if (!obj.readyCheck && !waitForDevices) {
                delete applicationWindow.activityReadinessWaits[key];
                proceed(obj);
                return;
            }

            requestSequenceReadiness(activityId, cmdId, function(summary) {
                const current = EntityController.get(activityId);

                if (!current) {
                    delete applicationWindow.activityReadinessWaits[key];
                    return;
                }

                if (summary && summary.verdict === "ready") {
                    delete applicationWindow.activityReadinessWaits[key];
                    proceed(current);
                    return;
                }

                // the wakeup is reported after the fact, so the window opens while we are already waiting: give
                // the sequence the full window from that point, the way EntityController extends its commands
                if (!windowSeen && EntityController.resumeWindow) {
                    windowSeen = true;
                    deadline = Math.max(deadline, Date.now() + EntityController.resumeTimeout);
                }

                // Not ready, or the check itself failed - right after a wakeup that usually means the connection
                // to the core is still coming back. Both are worth waiting out, for as long as the resume budget
                // lasts: waiting past a lost connection is pointless, nothing can be sent over it and the devices
                // cannot come back before it does.
                if (waitForDevices && EntityController.resumePending && ui.coreConnected && Date.now() < deadline) {
                    applicationWindow.activityReadinessWaits[key] = true;
                    ui.setTimeOut(1000, step);
                    return;
                }

                delete applicationWindow.activityReadinessWaits[key];

                // no report to show, or the user turned the check off: the check never holds the sequence back
                if (!summary || !current.readyCheck) {
                    proceed(current);
                    return;
                }

                readinessCheck.show(summary, function() {
                    // the activity may be gone by the time the user answers
                    const target = EntityController.get(activityId);

                    if (target) {
                        proceed(target);
                    }
                });
            });
        }

        step();
    }

    Connections {
        target: ui.inputController
        ignoreUnknownSignals: true

        function onGlobalPowerLongPressed() {
            if (!SoftwareUpdate.updateInProgress) {
                powerOffLoader.active = true;
            }
        }
    }

    Components.ButtonNavigation {
        overrideActive: true
        defaultConfig: {
            "VOICE": {
                "long_press": function() {
                    if (!isSecondContainerLoaded || (isSecondContainerLoaded && !root.isActivityOpen)) {
                        voice.start(Config.voiceAssistantId, Config.voiceAssistantProfileId);
                    }
                },
                "released": function() {
                    if (!isSecondContainerLoaded || (isSecondContainerLoaded && !root.isActivityOpen)) {
                        voice.stop();
                    }
                }
            }
        }
    }

    Item {
        id: root
        objectName: "root"
        width: ui.width
        height: ui.height

        anchors { verticalCenter: parent.verticalCenter; horizontalCenter: parent.horizontalCenter }
        transformOrigin: Item.Center

        Behavior on anchors.verticalCenterOffset {
            PropertyAnimation { duration: 300; easing.type: Easing.OutExpo }
        }

        property alias containerMain: containerMain
        property alias containerMainItem: containerMain.item
        property alias activityLoading: activityLoading
        property alias loading: loading
        property alias volume: volume
        property alias keyboard: keyboard
        property alias keyboardInputField: keyboardInputField
        property bool isActivityOpen: false

        Loader {
            id: containerMain
            anchors.fill: parent
            asynchronous: true
        }

        Connections {
            target: ui
            ignoreUnknownSignals: true

            function onConfigLoaded() {
                if (!ui.isOnboarding) {
                    if (ui.pages.count === 0) {
                        containerMain.source = "qrc:/NoPage.qml";
                    } else {
                        containerMain.source = "qrc:/MainContainer.qml";
                    }
                }
            }

            function onIsOnboardingChanged() {
                if (!ui.isOnboarding) {
                    if (ui.pages.count === 0) {
                        containerMain.source = "qrc:/NoPage.qml";
                    } else {
                        containerMain.source = "qrc:/MainContainer.qml";
                    }
                } else {
                    containerMain.source = "qrc:/OnboardingContainer.qml";
                }
            }

            function onIsNoProfileChanged() {
                if (!ui.isOnboarding) {
                    loadingFirst.stop();

                    containerSecond.close();
                    containerThird.close();

                    if (ui.profiles.count === 0) {
                        containerMain.setSource("qrc:/components/ProfileAdd.qml", { state: "visible", noProfile: true })
                    } else {
                        containerMain.setSource("qrc:/components/ProfileSwitch.qml", { state: "visible", noProfile: true })
                    }
                }
            }
        }

        Connections {
            target: EntityController
            ignoreUnknownSignals: true

            // an activity turned on without being started here, e.g. through the API: optionally
            // bring its screen up, replacing whatever is currently open
            function onActivityStartedExternally(entityId) {
                if (!Config.openActivityOnApiStart || ui.isOnboarding) {
                    return;
                }

                const entityObj = EntityController.get(entityId);

                if (!entityObj) {
                    return;
                }

                console.debug("Opening activity started via the API:", entityId);
                openActivity(entityObj);
            }
        }

        Connections {
            target: ui.pages
            ignoreUnknownSignals: true

            function onCountChanged() {
                if (!ui.isOnboarding) {
                    if (ui.pages.count === 0) {
                        containerMain.source = "qrc:/NoPage.qml";
                    } else {
                        containerMain.source = "qrc:/MainContainer.qml";
                    }
                }
            }
        }

        Popup {
            id: containerSecond
            objectName: "containerSecond"
            width: parent.width; height: parent.height
            modal: false
            closePolicy: Popup.NoAutoClose
            padding: 0

            property alias loader: loader

            Behavior on y {
                PropertyAnimation { duration: 300; easing.type: Easing.OutExpo }
            }

            background: Item {}

            SequentialAnimation {
                id: containerSecondHideAnimation
                running: false
                alwaysRunToEnd: true

                ParallelAnimation {
                    NumberAnimation { target: containerSecond; properties: "scale"; from: 1.0; to: 0.7; easing.type: Easing.OutExpo; duration: 300 }
                    NumberAnimation { target: containerSecond; properties: "x"; from: 0; to: -ui.width; easing.type: Easing.InExpo; duration: 300 }
                }
            }

            SequentialAnimation {
                id: containerSecondShowAnimation
                running: false
                alwaysRunToEnd: true

                PauseAnimation { duration: 200 }
                ParallelAnimation {
                    NumberAnimation { target: containerSecond; properties: "scale"; from: 0.7; to: 1.0; easing.type: Easing.InExpo; duration: 300 }
                    NumberAnimation { target: containerSecond; properties: "x"; from: -ui.width; to: 0; easing.type: Easing.OutExpo; duration: 300 }
                }
            }

            Loader {
                id: loader
                anchors.fill: parent
                asynchronous: true
                active: false

                property bool openAfterLoad: false

                onActiveChanged: {
                    if (active) {
                        containerSecond.open();
                    }
                }

                onStatusChanged: {
                    if (status == Loader.Ready && loader.openAfterLoad) {
                        loader.item.open();
                    } else if (status == Loader.Error) {
                        // Nothing was loaded, so there is no item that could ever emit closed() - the only
                        // thing that releases the container again. Without this the container stays active
                        // and open, and loadSecondContainer() refuses every screen from then on.
                        // Entity screens come from EntityController.screenUrl(), which only returns screens the
                        // testEntityScreens unit test found in the qrc: this is the safety net if one is missing.
                        console.warn("Second container failed to load:", loader.source);
                        loader.source = "";
                        loader.active = false;
                        containerSecond.close();
                        root.isActivityOpen = false;
                    }
                }
            }

            // a web view waits for the screen it opens on top of (openWebView())
            Connections {
                target: loader

                function onStatusChanged() {
                    if (loader.status === Loader.Ready) {
                        Qt.callLater(applicationWindow.openPendingWebView);
                    }
                }
            }

            Connections {
                target: loader.item
                ignoreUnknownSignals: true

                function onClosed() {
                    console.info("Second container closed", loader.source);
                    loader.source = "";
                    loader.active = false
                    containerSecond.close();
                    root.isActivityOpen = false;
                }
            }
        }

        Popup {
            id: containerThird
            objectName: "containerThird"
            width: parent.width; height: parent.height
            modal: false
            closePolicy: Popup.NoAutoClose
            padding: 0
            x: ui.width
            scale: 0.7

            property alias loaderThird: loaderThird

            Behavior on y {
                PropertyAnimation { duration: 300; easing.type: Easing.OutExpo }
            }

            background: Item {}

            enter: Transition {
                SequentialAnimation {
                    PauseAnimation { duration: 200 }
                    ParallelAnimation {
                        NumberAnimation { properties: "scale"; from: 0.7; to: 1.0; easing.type: Easing.InExpo; duration: 300 }
                        NumberAnimation { properties: "x"; from: ui.width; to: 0; easing.type: Easing.OutExpo; duration: 300 }
                    }
                }
            }

            exit: Transition {
                SequentialAnimation {
                    ParallelAnimation {
                        NumberAnimation { properties: "scale"; from: 1.0; to: 0.7; easing.type: Easing.OutExpo; duration: 300 }
                        NumberAnimation { properties: "x"; from: 0; to: ui.width; easing.type: Easing.InExpo; duration: 300 }
                    }
                    PropertyAction { target: loaderThird; property: "source"; value: "" }
                    PropertyAction { target: loaderThird; property: "active"; value: false }
                }
            }

            Loader {
                id: loaderThird
                anchors.fill: parent
                asynchronous: true
                active: false

                property bool openAfterLoad: false

                onActiveChanged: {
                    if (active) {
                        containerThird.open();
                    }
                }

                onStatusChanged: {
                    if (status == Loader.Ready && loaderThird.openAfterLoad) {
                        loaderThird.item.open(true);
                        containerSecondHideAnimation.start();
                    } else if (status == Loader.Error) {
                        // Same as for the second container: without an item nothing ever emits closed(), and
                        // loadThirdContainer() would refuse every further screen. The exit transition resets
                        // the loader, so this leaves exactly the state a regular close does. The hide
                        // animation of the second container has not been started, nothing was shown yet.
                        console.warn("Third container failed to load:", loaderThird.source);
                        containerThird.close();
                    }
                }
            }

            // a web view waits for the screen it replaces (openWebView())
            Connections {
                target: loaderThird

                function onActiveChanged() {
                    if (!loaderThird.active) {
                        Qt.callLater(applicationWindow.openPendingWebView);
                    }
                }
            }

            Connections {
                target: loaderThird.item
                ignoreUnknownSignals: true

                function onClosed() {
                    console.info("Third container closed", loaderThird.source);
                    // HOME on a fullscreen web view: the screen below it closes as well
                    const toHome = loaderThird.item && loaderThird.item.closeToHome === true;
                    containerThird.close();
                    containerSecondShowAnimation.start();
                    if (toHome) {
                        applicationWindow.closeScreenBelowWebView();
                    }
                }
            }
        }

        ActivityComponents.LoadingScreen {
            id: activityLoading

            // a web view opened by a step of the sequence waits for the activity screen (openWebView())
            onClosed: Qt.callLater(applicationWindow.openPendingWebView)
        }

        Components.LoadingScreen {
            id: loading
            objectName: "loading"
        }

        Components.LoadingFirst {
            id: loadingFirst
        }

        Components.VolumeOverlay {
            id: volume
            anchors.centerIn: parent
        }

        Components.VoiceOverlay {
            id: voice
            anchors.centerIn: parent
        }

        Loader {
            id: chargingScreenLoader
            anchors.fill: parent
            asynchronous: true
            active: false
            source: "qrc:/components/ChargingScreen.qml"

            onStatusChanged: {
                if (status == Loader.Ready) {
                    item.open();
                }
            }

            Connections {
                target: Battery
                ignoreUnknownSignals: true

                function onPowerSupplyChanged(value) {
                    if (value) {
                        console.info("Charging screen: power supply connected");
                        chargingScreenLoader.active = true;
                        SoundEffects.play(SoundEffects.BatteryCharge);
                    } else {
                        if (chargingScreenLoader.active) {
                            chargingScreenLoader.item.close();
                        }
                    }
                }
            }

            Connections {
                target: Power
                ignoreUnknownSignals: true

                function onPowerModeChanged(fromPowerMode, toPowerMode) {
                    if (toPowerMode === PowerModes.Normal && fromPowerMode !== PowerModes.Idle && Battery.isCharging && Battery.powerSupply) {
                        console.info("Charging screen: woke up while charging");
                        chargingScreenLoader.active = true;
                    }
                }
            }

            Connections {
                target: chargingScreenLoader.item
                ignoreUnknownSignals: true

                function onClosed() {
                    chargingScreenLoader.active = false;
                }
            }
        }

        Loader {
            id: powerOffLoader
            anchors.fill: parent
            asynchronous: true
            active: false
            source: "qrc:/components/Poweroff.qml"

            onStatusChanged: {
                if (status == Loader.Ready) {
                    powerOffLoader.item.open();
                }
            }

            Connections {
                target: powerOffLoader.item
                ignoreUnknownSignals: true

                function onClosed() {
                    powerOffLoader.active = false;
                }
            }
        }

        Softwareupdate.UpdateProgress {
            id: updateProgress

            Connections {
                target: SoftwareUpdate
                ignoreUnknownSignals: true

                function onUpdateStarted() {
                    updateProgress.open();
                }
            }
        }

        Components.Notification {}
        Components.ActionableNotification {}
        Components.ReadinessCheck {
            id: readinessCheck
        }

        Loader {
            id: remoteOpenLoader
            objectName: "remoteOpenLoader"
            anchors.fill: parent
            asynchronous: true
            active: false
            source: "qrc:/components/RemoteOpen.qml"

            onStatusChanged: {
                if (status == Loader.Ready) {
                    remoteOpenLoader.item.open();
                }
            }

            onActiveChanged: {
                if (active) {
                    keyboard.hide();
                }
            }
        }

        Rectangle {
            parent:keyboard
            width: keyboard.width
            height: keyboard.height
            color: colors.black
            opacity: ui.globalBrightness
            z: 5000
        }

        Rectangle {
            id: keyboardInputField
            parent: Overlay.overlay
            width: parent.width
            height: parent.height - keyboard.height + 10
            color: colors.black
            state: "hidden"
            z: 10000
            anchors.top: parent.top

            property QtObject originObj
            property alias keyboardInput: keyboardInput

            function show(obj, label = "") {
                if (keyboardInputField.state === "hidden") {
                    console.debug("Show input", obj, label);
                    keyboardInputField.originObj = obj;

                    keyboardInput.inputValue = obj.inputValue;
                    keyboardInput.inputField.placeholderText = obj.inputField.placeholderText;
                    keyboardInput.inputField.inputMethodHints = obj.inputField.inputMethodHints;
                    // the limits of the field (an IPv4 address) hold while typing in the overlay as well
                    keyboardInput.inputField.validator = obj.inputField.validator;
                    keyboardInput.errorMsg = obj.errorMsg;
                    keyboardInput.password = obj.password;

                    if (keyboardInput.password) {
                        keyboardInput.inputField.passwordMaskDelay = obj.inputField.passwordMaskDelay;

                    }

                    if (label !== "") {
                        keyboardInputLabel.text = label;
                        keyboardInputLabel.visible = true;
                    }

                    keyboardInputField.state = "visible";
                    ui.setTimeOut(200, () => { keyboardInput.focus(); });
                }
            }

            // OK, or "Next" of the numeric keypad: a field with a next field of its form (InputField.nextField)
            // continues there, any other field closes the keyboard as before
            function next() {
                const target = keyboardInputField.originObj ? keyboardInputField.originObj.nextField : null;
                if (!target) {
                    keyboard.hide();
                    return;
                }
                keyboardInputField.hide();
                // deferred: the key press is still on its way to the focused field (docs/key-navigation.md, section 1).
                // A field of a page that manages its focus opens the overlay itself (openKeyboard()).
                Qt.callLater(function() {
                    if (typeof target.openKeyboard === "function") {
                        target.openKeyboard();
                    } else {
                        target.focus();
                    }
                });
            }

            function hide() {
                if (keyboardInputField.state === "visible") {
                    console.debug("Hide input");
                    keyboardInputField.originObj.inputValue = keyboardInput.inputValue;
                    keyboardInputField.originObj.edited();

                    keyboardInputField.state = "hidden";
                    keyboardInputLabel.visible = false;
                }
            }

            states: [
                State {
                    name: "hidden"
                    PropertyChanges { target: keyboardInputField; anchors.topMargin: -keyboardInputField.height; opacity: 0; visible: false }
                },
                State {
                    name: "visible"
                    PropertyChanges { target: keyboardInputField; anchors.topMargin: 0; opacity: 1; visible: true }
                }
            ]
            transitions: [
                Transition {
                    from: "visible"
                    to: "hidden"
                    SequentialAnimation {
                        PropertyAnimation { target: keyboardInputField; properties: "anchors.topMargin, opacity"; easing.type: Easing.OutExpo; duration: 300 }
                        PropertyAnimation { target: keyboardInputField; properties: "visible"; duration: 0 }
                        ScriptAction { script: buttonNavigation.releaseControl() }
                    }
                },
                Transition {
                    from: "hidden"
                    to: "visible"
                    SequentialAnimation {
                        PropertyAnimation { target: keyboardInputField; properties: "visible"; duration: 0 }
                        // The input as soon as the overlay is visible (the input controller skips hidden owners), before
                        // its field takes the focus: a settings page that manages its focus (ButtonNavigation.manageFocus)
                        // would take the focus back while it still owns the input, and park it when it loses the input
                        // later, which hides the input method and closes this overlay again.
                        ScriptAction { script: buttonNavigation.takeControl() }
                        PropertyAnimation { target: keyboardInputField; properties: "anchors.topMargin, opacity"; easing.type: Easing.OutExpo; duration: 300 }
                    }
                }
            ]

            Components.ButtonNavigation {
                id: buttonNavigation
                defaultConfig: {
                    "HOME": {
                        "pressed": function() {
                            keyboard.hide();
                        }
                    },
                    "BACK": {
                        "pressed": function() {
                            keyboard.hide();
                        }
                    },
                    "DPAD_MIDDLE": {
                        "pressed": function() {
                            keyboardInputField.next();
                        }
                    }
                }
            }

            Text {
                id:  keyboardInputLabel
                width: parent.width
                height: visible ? implicitHeight : 0
                color: colors.offwhite
                anchors { top: parent.top; topMargin: 10 }
                maximumLineCount: 1
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                font: fonts.primaryFont(30)
                visible: false
            }

            Components.InputField {
                id: keyboardInput
                width: parent.width - 40
                anchors { top: keyboardInputLabel.bottom; topMargin: 10; horizontalCenter: parent.horizontalCenter }
            }

            Components.Button {
                text: qsTr("Done")
                width: parent.width - 40
                anchors { top: keyboardInput.bottom; topMargin: 20; horizontalCenter: parent.horizontalCenter }
                trigger: function() {
                    keyboard.hide();
                }
            }

            Rectangle {
                anchors.fill: parent
                color: colors.black
                opacity: ui.globalBrightness
            }
        }

        InputPanel {
            id: keyboard
            objectName: "keyboard"
            width: ui.width
            x: hiddenX
            y: hiddenY

            property int hiddenX
            property int hiddenY
            property int visibleX
            property int visibleY

            signal opened()
            signal closed()

            transformOrigin: Item.Center

            function show() {
                keyboard.active = true;
                keyboard.opened();
            }

            function hide() {
                if (keyboard.active) {
                    keyboard.active = false;
                    keyboard.closed();
                    keyboardInputField.hide();
                }
            }

            Connections{
                target: Qt.inputMethod

                function onVisibleChanged(){
                    if(!Qt.inputMethod.visible){
                        keyboard.hide();
                    } else {
                        keyboard.show();
                    }
                }
            }

            states: State {
                name: "visible"
                when: keyboard.active
                PropertyChanges {
                    target: keyboard
                    x: visibleX
                    y: visibleY
                }
            }
            transitions: Transition {
                id: inputPanelTransition
                from: ""; to: "visible"
                reversible: true
                ParallelAnimation {
                    NumberAnimation {
                        properties: "x, y"
                        duration: 300
                        easing.type: Easing.InOutExpo
                    }
                }
            }
        }

    } // end root

    Rectangle {
        anchors.fill: parent
        parent: Overlay.overlay
        color: colors.black
        opacity: ui.globalBrightness
        layer.enabled: true
        z: 4000

        // not an OpacityAnimator: an animator runs on the render thread and cannot finish while the window is hidden
        // with the display off, and until it does Qt wakes the main thread at the display refresh rate. The brightness
        // is set at start-up, also when the UI starts with the display off.
        Behavior on opacity {
            NumberAnimation { duration: 300 }
        }
    }

    Component.onCompleted: {
        ui.inputController.setSource(applicationWindow);
        VirtualKeyboardSettings.locale = Qt.binding(function() { return Config.language })

        if (ui.isOnboarding) {
            loadingFirst.stop();
            containerMain.source = "qrc:/OnboardingContainer.qml";
        }
    }
}

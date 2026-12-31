// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtGraphicalEffects 1.0

import Haptic 1.0

import Entity.Controller 1.0

import "qrc:/components" as Components

Rectangle {
    id: entityList
    color: colors.black

    signal closed()

    property bool inputHasFocus: false
    property var openTrigger: function() {}
    property var closeTrigger: function() {}
    property var okTrigger: function() {}
    property string okText: qsTr("Add")
    property bool entityDescriptionIntegration: false
    property bool closeListOnTrigger: true
    property bool showCloseIcon: false
    property string integrationId

    property alias title: titleText.text
    property alias description: descriptionText.text
    property alias itemList: itemList
    property alias count: itemList.count
    property QtObject model

    /** KEYPAD SELECTION **/
    // Driven by the hosting layer's button navigation, not the keyboard focus: the model is reset on
    // every init / search / filter, which would destroy a focused delegate. The host extends its
    // button navigation with keypadConfig() and sets keypadSelected while the selection is on this
    // list. The selection walks three zones: the filter button, the rows, and the footer buttons.
    property bool keypadSelected: false

    enum Zone { Header, List, Footer }
    property int zone: EntityList.Zone.List
    // 0 = Select all / Clear, 1 = Add / Remove
    property int footerIndex: 1

    // An empty list has no row to stand on: the selection is on the filter button then, also when the
    // list never loads (an integration in error), not only once the answer of the core arrived.
    readonly property bool headerSelected: entityList.zone === EntityList.Zone.Header
                                           || (entityList.zone === EntityList.Zone.List && itemList.count === 0)

    function normalizeZone() {
        if (entityList.zone === EntityList.Zone.List && itemList.count === 0) {
            entityList.zone = EntityList.Zone.Header;
        }
    }

    // returns false when the selection would leave the list, so the host can move on
    function moveSelection(delta) {
        entityList.normalizeZone();

        if (entityList.zone === EntityList.Zone.Header) {
            if (delta < 0) {
                return false;
            }

            // an empty list has no row to land on: go straight to the footer buttons
            if (itemList.count === 0) {
                entityList.zone = EntityList.Zone.Footer;
                return true;
            }

            entityList.zone = EntityList.Zone.List;
            if (itemList.currentIndex < 0) {
                itemList.currentIndex = 0;
            }
            return true;
        }

        if (entityList.zone === EntityList.Zone.Footer) {
            if (delta > 0) {
                return false;
            }

            entityList.zone = itemList.count > 0 ? EntityList.Zone.List : EntityList.Zone.Header;
            return true;
        }

        // the selection can sit on the (empty) list after a reset: leave it in the direction pressed
        // instead of bouncing between the filter button and an invisible row
        if (itemList.count === 0) {
            entityList.zone = delta > 0 ? EntityList.Zone.Footer : EntityList.Zone.Header;
            return true;
        }

        const next = itemList.currentIndex + delta;
        if (next < 0) {
            entityList.zone = EntityList.Zone.Header;
            return true;
        }

        if (next >= itemList.count) {
            if (entityList.model.canLoadMore()) {
                entityList.loadMoreItems();
                return true;
            }

            entityList.zone = EntityList.Zone.Footer;
            return true;
        }

        itemList.currentIndex = next;
        return true;
    }

    // LEFT / RIGHT between the two footer buttons; false outside the footer so the host can use
    // the keys for something else (tabs)
    function moveFooter(delta) {
        if (entityList.zone !== EntityList.Zone.Footer) {
            return false;
        }

        entityList.footerIndex = Math.min(1, Math.max(0, entityList.footerIndex + delta));
        return true;
    }

    function selectLast() {
        entityList.zone = EntityList.Zone.Footer;
        entityList.footerIndex = 1;
    }

    function activateSelection() {
        entityList.normalizeZone();

        switch (entityList.zone) {
        case EntityList.Zone.Header:
            entityFilterPopup.open();
            break;
        case EntityList.Zone.Footer:
            if (entityList.footerIndex === 1) {
                buttonOk.activate();
            } else {
                selectAllButton.activate();
            }
            break;
        default:
            const item = itemList.currentItem;
            if (item) {
                entityList.model.setSelected(item.key, !item.selected);
            }
        }
    }

    // the DPAD handlers for the host's ButtonNavigation.extendDefaultConfig()
    function keypadConfig() {
        return {
            "DPAD_DOWN": { "pressed": function() { entityList.moveSelection(1); } },
            "DPAD_UP": { "pressed": function() { entityList.moveSelection(-1); } },
            "DPAD_LEFT": { "pressed": function() { entityList.moveFooter(-1); } },
            "DPAD_RIGHT": { "pressed": function() { entityList.moveFooter(1); } },
            "DPAD_MIDDLE": { "pressed": function() { entityList.activateSelection(); } }
        };
    }

    function resetSelection() {
        entityList.zone = EntityList.Zone.List;
        entityList.footerIndex = 1;
        itemList.currentIndex = 0;
    }

    // the first d-pad press after typing in the search field takes the keyboard down
    Connections {
        target: ui.inputController

        function onKeypadActiveChanged() {
            if (ui.inputController.keypadActive && entityList.inputHasFocus) {
                keyboard.hide();
                entityList.inputHasFocus = false;
            }
        }
    }

    // The search term and the filters belong to one visit of the list: opening it reloads the list
    // unfiltered, so the search field and the filter check marks are cleared with it. Without this the
    // list came back showing every entity while the header still claimed a search term and filters.
    // Set while the reset runs so that emptying the input field does not trigger another search.
    property bool resettingSearch: false

    function resetSearchAndFilters() {
        entityList.resettingSearch = true;
        entitySearch.clear();

        for (let i = 0; i < filterTypesListModel.count; i++) {
            filterTypesListModel.get(i).typeChecked = false;
        }

        entityList.resettingSearch = false;
    }

    function open() {
        resetSearchAndFilters();
        entityList.model.init(entityList.integrationId);
        stopLoading();
        resetSelection();
        openTrigger();
    }

    function close() {
        keyboard.hide();
        closeTrigger();
        entityList.closed();
        entityList.model.clear();
    }

    function startLoading() {
        loadingIndicatorTimeoutTimer.start();
        loadingIndicator.state = "visible";
    }

    function stopLoading() {
        loadingIndicatorTimeoutTimer.stop();
        loadingIndicator.state = "hidden";
    }

    function loadMoreItems() {
        if (entityList.model.canLoadMore()) {
            entityList.startLoading();
            entityList.model.loadMore();
        }
    }

    Connections {
        target: entityList.model

        function onEntitiesLoaded(count) {
            entityList.stopLoading();
            // a model reset leaves the view without a current row; with no rows at all the selection
            // moves to the filter button, so something is outlined
            if (entityList.zone === EntityList.Zone.List) {
                if (itemList.count === 0) {
                    entityList.zone = EntityList.Zone.Header;
                } else if (itemList.currentIndex < 0) {
                    itemList.currentIndex = 0;
                }
            }
        }
    }

    MouseArea {
        anchors.fill: parent
    }

    Item {
        id: titleContainer
        width: parent.width
        height: childrenRect.height + 20
        z: 200
        anchors { horizontalCenter: parent.horizontalCenter; top: parent.top }

        Text {
            id: titleText
            height: text == "" ? 0 : titleText.implicitHeight
            width: parent.width
            wrapMode: Text.WordWrap
            elide: Text.ElideRight
            maximumLineCount: 2
            color: colors.offwhite
            horizontalAlignment: Text.AlignHCenter
            anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: 10 }
            font: fonts.primaryFont(30)
        }

        Components.Icon {
            size: 60
            icon: "uc:xmark"
            color: colors.offwhite
            anchors { top: parent.top; right: parent.right }
            visible: entityList.showCloseIcon

            Components.HapticMouseArea {
                anchors.fill: parent
                onClicked: {
                    entityList.close();
                }
            }
        }

        Text {
            id: descriptionText
            height: text == "" ? 0 : descriptionText.implicitHeight
            width: parent.width
            wrapMode: Text.WordWrap
            elide: Text.ElideRight
            maximumLineCount: 2
            color: colors.textSecondary
            horizontalAlignment: Text.AlignHCenter
            anchors { horizontalCenter: parent.horizontalCenter; top:titleText.bottom; topMargin: 5 }
            font: fonts.help()
        }

        RowLayout {
            id: searchFieldContainer
            width: parent.width - 20
            clip: true
            spacing: 10
            anchors { top: descriptionText.bottom; horizontalCenter: parent.horizontalCenter }

            Behavior on height {
                NumberAnimation { easing.type: Easing.OutExpo; duration: 200 }
            }

            Components.SearchField {
                id: entitySearch

                Layout.fillWidth: true

                placeholderText: qsTr("Search")

                inputField.onFocusChanged: {
                    if (inputField.focus) {
                        inputHasFocus = true;
                    } else {
                        if (keyboard.active) {
                            inputField.forceActiveFocus();
                        }
                    }
                }
                inputField.onTextChanged: {
                    if (entityList.resettingSearch) {
                        return;
                    }

                    entityList.model.search(inputField.text);
                }
            }

            Rectangle {
                id: filterButton
                Layout.preferredHeight: entitySearch.height
                Layout.preferredWidth: entitySearch.height

                // a light fill while a filter is active; the ring is the keypad selection
                color: entityList.model.filtered ? colors.textPrimary : colors.transparent
                radius: ui.cornerRadiusSmall

                Components.Selectable {
                    radius: parent.radius
                    selected: entityList.keypadSelected && entityList.headerSelected
                }

                Behavior on color {
                    ColorAnimation { duration: 300 }
                }

                Components.Icon {
                    icon: "uc:filter"
                    color: entityList.model.filtered ? colors.bg : colors.textPrimary
                    size: 80
                    anchors.centerIn: parent

                    Behavior on color {
                        ColorAnimation { duration: 300 }
                    }
                }

                Components.HapticMouseArea {
                    anchors.fill: parent
                    onClicked: {
                        entityFilterPopup.open();
                    }
                }
            }
        }

        Popup {
            id: entityFilterPopup

            parent: Overlay.overlay
            width: parent.width; height: parent.height
            modal: false
            closePolicy: Popup.CloseOnPressOutside
            padding: 0

            // the header button the keypad selection is on: -1 the type rows, 0 Clear, 1 Done
            property int headerButton: -1

            onOpened: {
                filterTypesListView.currentIndex = 0;
                entityFilterPopup.headerButton = -1;
                entityFilterPopupButtonNavigation.takeControl();
            }

            onClosed: {
                entityFilterPopupButtonNavigation.releaseControl();
            }

            enter: Transition {
                NumberAnimation { property: "opacity"; from: 0.0; to: 1.0; easing.type: Easing.OutExpo; duration: 300 }
                NumberAnimation { target: entityFilterContainer; property: "anchors.bottomMargin"; from: -entityFilterContainer.height; to: -ui.cornerRadiusLarge; easing.type: Easing.OutExpo; duration: 300 }
            }

            exit: Transition {
                NumberAnimation { target: entityFilterContainer; property: "anchors.bottomMargin"; from: -ui.cornerRadiusLarge; to: -entityFilterContainer.height; easing.type: Easing.InExpo; duration: 300 }
                NumberAnimation { property: "opacity"; from: 1.0; to: 0.0; easing.type: Easing.InExpo; duration: 300 }
            }

            // the sheet owns the input while it is open: DPAD_UP / DOWN walk the filter rows, DPAD_UP on
            // the first row selects Done in the header, DPAD_LEFT / RIGHT move between Clear and Done there.
            // DPAD_MIDDLE toggles the row or activates the button; on the rows DPAD_LEFT clears all
            // filters. BACK / HOME close the sheet.
            Components.ButtonNavigation {
                id: entityFilterPopupButtonNavigation
                defaultConfig: {
                    "DPAD_DOWN": {
                        "pressed": function() {
                            if (entityFilterPopup.headerButton >= 0) {
                                entityFilterPopup.headerButton = -1;
                                return;
                            }

                            filterTypesListView.incrementCurrentIndex();
                        }
                    },
                    "DPAD_UP": {
                        "pressed": function() {
                            if (entityFilterPopup.headerButton >= 0) {
                                return;
                            }

                            if (filterTypesListView.currentIndex <= 0) {
                                entityFilterPopup.headerButton = 1;
                                return;
                            }

                            filterTypesListView.decrementCurrentIndex();
                        }
                    },
                    "DPAD_MIDDLE": {
                        "pressed": function() {
                            if (entityFilterPopup.headerButton === 0) {
                                clearFiltersButton.activate();
                            } else if (entityFilterPopup.headerButton === 1) {
                                filterDoneButton.activate();
                            } else if (filterTypesListView.currentItem) {
                                filterTypesListView.currentItem.toggle();
                            }
                        }
                    },
                    "DPAD_LEFT": {
                        "pressed": function() {
                            if (entityFilterPopup.headerButton >= 0) {
                                entityFilterPopup.headerButton = 0;
                                return;
                            }

                            clearFiltersButton.activate();
                        }
                    },
                    "DPAD_RIGHT": {
                        "pressed": function() {
                            if (entityFilterPopup.headerButton >= 0) {
                                entityFilterPopup.headerButton = 1;
                            }
                        }
                    },
                    "BACK": {
                        "pressed": function() {
                            entityFilterPopup.close();
                        }
                    },
                    "HOME": {
                        "pressed": function() {
                            entityFilterPopup.close();
                        }
                    }
                }
            }

            background: Components.Dim {
                MouseArea {
                    anchors.fill: parent
                    onClicked: entityFilterPopup.close()
                }
            }

            contentItem: Item {
                // a bottom sheet (docs/design-system.md section 5): black with a divider edge
                Item {
                    id: entityFilterContainer
                    width: parent.width
                    height: entityFilterContainerContent.height + ui.cornerRadiusLarge
                    anchors.bottom: parent.bottom

                    Components.Sheet {
                        anchors.fill: parent
                    }

                    MouseArea {
                        anchors.fill: parent
                    }

                    ColumnLayout {
                        id: entityFilterContainerContent

                        width: parent.width
                        spacing: 10

                        RowLayout {
                            Layout.fillWidth: true
                            Layout.leftMargin: 20
                            Layout.rightMargin: 20

                            // Clear and Done are buttons, not text actions (docs/design-system.md, I-09)
                            Components.Button {
                                id: clearFiltersButton
                                //: Button that clears the active filters in the entity list.
                                text: qsTr("Clear")
                                variant: "secondary"
                                highlight: entityFilterPopup.headerButton === 0 && ui.keyNavigationActive
                                trigger: function() {
                                    entityList.model.cleanEntityTypes();

                                    for (let i = 0; i < filterTypesListView.count; i++) {
                                        filterTypesListView.model.get(i).typeChecked = false;
                                    }
                                }
                            }

                            Text {
                                Layout.fillWidth: true

                                text: qsTr("Filters")
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                maximumLineCount: 1
                                elide: Text.ElideRight
                                color: colors.textPrimary
                                font: fonts.title()
                            }

                            Components.Button {
                                id: filterDoneButton
                                text: qsTr("Done")
                                highlight: entityFilterPopup.headerButton === 1 && ui.keyNavigationActive
                                trigger: function() {
                                    entityFilterPopup.close();
                                }
                            }
                        }

                        Components.Divider {}

                        ListView {
                            id: filterTypesListView
                            Layout.fillWidth: true
                            // all rows, or scrolling below the header when the screen is too low for them
                            Layout.preferredHeight: Math.min(count * (60 + spacing) - spacing, entityFilterPopup.height - 160)
                            Layout.topMargin: 10
                            Layout.leftMargin: 20
                            Layout.rightMargin: 20
                            Layout.bottomMargin: 20

                            interactive: contentHeight > height
                            clip: interactive
                            spacing: 10
                            model: ListModel {
                                id: filterTypesListModel

                                ListElement {
                                    typeName: qsTr("Button")
                                    typeIcon: "uc:power-off"
                                    typeValue: EntityTypes.Button
                                    typeChecked: false
                                }
                                ListElement {
                                    typeName: qsTr("Climate")
                                    typeIcon: "uc:temperature-half"
                                    typeValue: EntityTypes.Climate
                                    typeChecked: false
                                }
                                ListElement {
                                    //: Entity type: blinds, shades, curtains. Not a lid or a book cover.
                                    typeName: qsTr("Cover")
                                    typeIcon: "uc:blinds"
                                    typeValue: EntityTypes.Cover
                                    typeChecked: false
                                }
                                ListElement {
                                    typeName: qsTr("Light")
                                    typeIcon: "uc:lightbulb"
                                    typeValue: EntityTypes.Light
                                    typeChecked: false
                                }
                                ListElement {
                                    typeName: qsTr("Media player")
                                    typeIcon: "uc:music"
                                    typeValue: EntityTypes.Media_player
                                    typeChecked: false
                                }
                                ListElement {
                                    //: Entity type: a numeric value with a range, for example a fan speed. Not a phone number.
                                    typeName: qsTr("Number")
                                    typeIcon: "uc:input-numeric"
                                    typeValue: EntityTypes.Number
                                    typeChecked: false
                                }
                                ListElement {
                                    //: Entity type: a choice of one option from a list, for example an input source. A noun, not the verb.
                                    typeName: qsTr("Select")
                                    typeIcon: "uc:list-dropdown"
                                    typeValue: EntityTypes.Select
                                    typeChecked: false
                                }
                                ListElement {
                                    typeName: qsTr("Sensor")
                                    typeIcon: "uc:sensor"
                                    typeValue: EntityTypes.Sensor
                                    typeChecked: false
                                }
                                ListElement {
                                    typeName: qsTr("Switch")
                                    typeIcon: "uc:light-switch"
                                    typeValue: EntityTypes.Switch
                                    typeChecked: false
                                }

                                // web views only with the firmware's web view library, like Settings > Web view
                                Component.onCompleted: {
                                    if (ui.webViewAvailable) {
                                        filterTypesListModel.append({
                                            //: Entity type: a web page shown on the remote
                                            typeName: qsTr("Web view"),
                                            typeIcon: "uc:globe",
                                            typeValue: EntityTypes.Webview,
                                            typeChecked: false
                                        });
                                    }
                                    // the same for the video library
                                    if (ui.videoAvailable) {
                                        filterTypesListModel.append({
                                            //: Entity type: the live picture of a camera
                                            typeName: qsTr("Video stream"),
                                            typeIcon: "uc:video",
                                            typeValue: EntityTypes.Video_stream,
                                            typeChecked: false
                                        });
                                    }
                                }
                            }

                            delegate: Item {
                                id: filterListViewDelegate
                                width: ListView.view.width
                                height: 60

                                property bool checked: entityList.model.containsEntityType(typeValue)
                                Component.onCompleted: typeChecked = false// entityList.model.containsEntityType(typeValue)

                                function toggle() {
                                    if (typeChecked) {
                                        entityList.model.removeEntityType(typeValue);
                                    } else {
                                        entityList.model.setEntityType(typeValue);
                                    }
                                    typeChecked = entityList.model.containsEntityType(typeValue);
                                }

                                // the ring around the selected type, inside the list's 20 px gutter
                                Components.Selectable {
                                    anchors { leftMargin: -12; rightMargin: -12 }
                                    selected: filterListViewDelegate.ListView.isCurrentItem && entityFilterPopup.headerButton < 0
                                }

                                RowLayout {
                                    anchors.fill: parent
                                    spacing: 20

                                    Components.Icon {
                                        size: 60
                                        color: colors.textPrimary
                                        icon: typeIcon
                                    }

                                    Text {
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 60
                                        text: typeName
                                        color: colors.textPrimary
                                        verticalAlignment: Text.AlignVCenter
                                        font: fonts.label()
                                    }

                                    Components.HapticMouseArea {
                                        Layout.preferredWidth: 60
                                        Layout.preferredHeight: 60
                                        Layout.alignment: Qt.AlignRight

                                        onClicked: {
                                            filterListViewDelegate.toggle();
                                        }

                                        Rectangle {
                                            width: 30
                                            height: width
                                            anchors.centerIn: parent
                                            color: typeChecked ? colors.white : colors.transparent
                                            radius: width / 2
                                            border {
                                                width: 1
                                                color: colors.light
                                            }

                                            Behavior on color {
                                                ColorAnimation { duration: 300 }
                                            }

                                            Components.Icon {
                                                size: parent.width
                                                color: colors.black
                                                icon: "uc:check"
                                                opacity: typeChecked ? 1 : 0

                                                Behavior on opacity {
                                                    NumberAnimation { duration: 300 }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

    }

    ListView {
        id: itemList
        width: parent.width
        height: parent.height - titleContainer.height
        anchors { horizontalCenter: parent.horizontalCenter; top: titleContainer.bottom; topMargin: 10; bottom: footer.top }
        clip: true

        maximumFlickVelocity: 6000
        flickDeceleration: 1000
        highlightMoveDuration: 200
        pressDelay: 200

        interactive: loadingIndicator.state == "hidden"

        model: entityList.model
        delegate: listItem

        onCurrentIndexChanged: {
            positionViewAtIndex(currentIndex, ListView.Contain);
            console.debug("Current index changed: " + currentIndex)
        }

        ScrollBar.vertical: ScrollBar {
            opacity: 0.5
        }

        currentIndex: 0

        property real lastY: 0

        //        onContentYChanged: {
        //            if(!moving){
        //                itemList.contentY = itemList.lastY+itemList.originY
        //            }
        //            itemList.lastY = itemList.contentY-itemList.originY
        //        }

        Text {
            //: No entities are in this list
            text: qsTr("No entities")
            color: colors.offwhite
            anchors { top: parent.top; topMargin: 80; horizontalCenter: parent.horizontalCenter }
            font: fonts.primaryFont(30)
            visible: itemList.count == 0
        }

        property bool loadMore: false

        onFlickStarted: {
            if (verticalVelocity > 0 && searchFieldContainer.height != 0) {
                searchFieldContainer.height = 0;
            } else if (verticalVelocity < 0 && searchFieldContainer.height == 0) {
                searchFieldContainer.height = searchFieldContainer.childrenRect.height + 20;
            }
        }

        onFlickEnded: {
            if (atYEnd) {
                entityList.loadMoreItems();
            }
        }
    }

    Item {
        width: parent.width; height: 60
        anchors { bottom: footer.top; horizontalCenter: parent.horizontalCenter }
        opacity: itemList.atYEnd ? 0 : 1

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

    Components.ScrollIndicator {
        parentObj: itemList
    }

    Rectangle {
        id: footer
        width: parent.width
        height: 80
        color: colors.black
        anchors.bottom: parent.bottom

        Components.Button {
            id: buttonOk
            text: entityList.okText
            width: (parent.width - 20 ) / 2
            anchors { right: parent.right; bottom: parent.bottom }
            highlight: entityList.keypadSelected && entityList.zone === EntityList.Zone.Footer
                       && entityList.footerIndex === 1 && ui.keyNavigationActive
            trigger: function() {
                entityList.okTrigger();

                if (entityList.closeListOnTrigger) {
                    entityList.close();
                }
            }
            opacity: itemList.count == 0 ? 0.3 : 1
            enabled: itemList.count != 0
        }

        Components.Button {
            id: selectAllButton
            text: entityList.model.allSelected ? qsTr("Clear") : qsTr("Select all")
            width: (parent.width - 20 ) / 2
            variant: "secondary"
            anchors { left: parent.left; bottom: parent.bottom }
            highlight: entityList.keypadSelected && entityList.zone === EntityList.Zone.Footer
                       && entityList.footerIndex === 0 && ui.keyNavigationActive
            trigger: function() {
                if (entityList.model.allSelected) {
                    entityList.model.clearSelected();
                } else {
                    entityList.model.selectAll();
                }
            }
            opacity: itemList.count == 0 ? 0.3 : 1
            enabled: itemList.count != 0
        }
    }

    MouseArea {
        anchors.fill: parent
        enabled: inputHasFocus
        onClicked: {
            keyboard.hide();
            entityList.inputHasFocus = false;
        }
    }

    Rectangle {
        id: loadingIndicator
        anchors.fill: itemList
        color: colors.black

        state: "visible"

        states: [
            State {
                name: "hidden"
                PropertyChanges { target: loadingIndicator; opacity: 0 }
                PropertyChanges { target: loadingIndicator; visible: false }
            },
            State {
                name: "visible"
                PropertyChanges { target: loadingIndicator; opacity: 1 }
                PropertyChanges { target: loadingIndicator; visible: true }
            }
        ]
        transitions: [
            Transition {
                to: "hidden"
                SequentialAnimation {
                    PropertyAnimation { target: loadingIndicator; properties: "opacity"; easing.type: Easing.OutExpo; duration: 300 }
                    PropertyAnimation { target: loadingIndicator; properties: "visible" }
                }
            },
            Transition {
                to: "visible";
                PropertyAnimation { target: loadingIndicator; properties: "visible" }
                PropertyAnimation { target: loadingIndicator; properties: "opacity"; easing.type: Easing.OutExpo; duration: 300 }
            }
        ]

        Text {
            id: loadingIndicatorText
            //: The application is loading
            text: qsTr("Loading")
            color: colors.offwhite
            anchors { horizontalCenter: parent.horizontalCenter; verticalCenter: parent.verticalCenter; verticalCenterOffset: -100 }
            font: fonts.primaryFont(30)
        }

        Item {
            id: entitiesLoadingIndicator
            width: 40; height: 40
            anchors { top: loadingIndicatorText.bottom; topMargin: 10;  horizontalCenter: parent.horizontalCenter }

            property int circleSize: 14

            Rectangle {
                id: fillCircle
                width: entitiesLoadingIndicator.circleSize; height: entitiesLoadingIndicator.circleSize
                radius: 7
                color: colors.offwhite
                x: 0
                z: 1
                anchors.verticalCenter: parent.verticalCenter
            }

            Rectangle {
                id: outlineCircle
                width: entitiesLoadingIndicator.circleSize; height: entitiesLoadingIndicator.circleSize
                radius: entitiesLoadingIndicator.circleSize/2
                color: colors.black
                border { color: colors.offwhite; width: 2 }
                x: 20
                z: 2
                anchors.verticalCenter: parent.verticalCenter
            }

            SequentialAnimation {
                id: integrationLoadinganimation
                running: loadingIndicator.visible
                loops: Animation.Infinite

                ParallelAnimation {
                    NumberAnimation { target: fillCircle; properties: "z"; to: 1; duration: 1  }
                    NumberAnimation { target: outlineCircle; properties: "z"; to: 2; duration: 1  }
                }

                ParallelAnimation {
                    NumberAnimation { target: fillCircle; properties: "x"; to: entitiesLoadingIndicator.circleSize; easing.type: Easing.OutExpo; duration: 400  }
                    NumberAnimation { target: outlineCircle; properties: "x"; to: 0; easing.type: Easing.OutExpo; duration: 400  }
                }

                PauseAnimation { duration: 500 }

                ParallelAnimation {
                    NumberAnimation { target: fillCircle; properties: "z"; to: 2; duration: 1  }
                    NumberAnimation { target: outlineCircle; properties: "z"; to: 1; duration: 1  }
                }

                ParallelAnimation {
                    NumberAnimation { target: fillCircle; properties: "x"; to: 0; easing.type: Easing.OutExpo; duration: 400  }
                    NumberAnimation { target: outlineCircle; properties: "x"; to: entitiesLoadingIndicator.circleSize; easing.type: Easing.OutExpo; duration: 400  }
                }

                PauseAnimation { duration: 500 }
            }
        }

        Timer {
            id: loadingIndicatorTimeoutTimer
            running: loadingIndicator.visible
            repeat: false
            interval: 5000

            onTriggered: entityList.stopLoading()
        }
    }

    Component {
        id: listItem

        Rectangle {
            width: ListView.view.width; height: entityInfoContainer.height + 40
            color: colors.transparent

            property bool isCurrentItem: ListView.isCurrentItem
            readonly property bool keypadCurrent: isCurrentItem && entityList.keypadSelected
                                                  && entityList.zone === EntityList.Zone.List && ui.keyNavigationActive
            property string key: itemKey
            property bool selected: itemSelected

            Components.Selectable {
                selected: parent.keypadCurrent
            }

            Components.Icon {
                id: entityIcon
                color: colors.offwhite
                icon: itemIcon
                anchors { left: parent.left; leftMargin: 10; verticalCenter: parent.verticalCenter; }
                size: 80
            }

            Item {
                id: entityInfoContainer
                width: ui.width - entityIcon.size - 110
                height: childrenRect.height
                anchors { left: entityIcon.right; leftMargin: 10; verticalCenter: parent.verticalCenter; }

                Text {
                    id: entityTitle
                    text: itemName
                    width: parent.width
                    wrapMode: Text.WrapAtWordBoundaryOrAnywhere
                    elide: Text.ElideRight
                    maximumLineCount: 2
                    color: colors.offwhite
                    anchors { left: parent.left; }
                    font: fonts.primaryFont(26)
                    lineHeight: 0.8
                }

                Text {
                    text: itemKey
                    width: parent.width
                    wrapMode: Text.WrapAtWordBoundaryOrAnywhere
                    elide: Text.ElideRight
                    maximumLineCount: 1
                    color: colors.textSecondary
                    anchors { left: parent.left; top: entityTitle.bottom; topMargin: 5 }
                    font: fonts.help()
                }
            }

            Item {
                width: 100; height: 100
                anchors { verticalCenter: parent.verticalCenter; right: parent.right; rightMargin: 10 }

                states: [
                    State {
                        name: "selected"
                        when: itemSelected
                        PropertyChanges { target: small; width: 24 }
                        PropertyChanges { target: large; height: 48 }
                    }
                ]
                transitions: [
                    Transition {
                        to: "selected"
                        reversible: true
                        SequentialAnimation {
                            PropertyAnimation { target: small; properties: "width"; easing.type: Easing.OutExpo; duration: 75 }
                            PropertyAnimation { target: large; properties: "height"; easing.type: Easing.OutExpo; duration: 100 }
                        }
                    }
                ]

                Item {
                    anchors { horizontalCenter: parent.horizontalCenter; horizontalCenterOffset: -10; verticalCenter: parent.verticalCenter }
                    rotation: 45
                    transformOrigin: Item.Center

                    Rectangle {
                        id: small
                        width: 0
                        height: 4
                        color: colors.offwhite
                    }

                    Rectangle {
                        id: large
                        width: 4
                        height: 0
                        color: colors.offwhite
                        anchors { bottom: small.bottom; right: small.right }
                    }
                }
            }

            Components.HapticMouseArea {
                anchors.fill: parent

                onClicked: {
                    entityList.model.setSelected(itemKey, !itemSelected);
                    entityList.itemList.currentIndex = index;

                }
            }
        }
    }
}

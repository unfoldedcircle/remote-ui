// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

// The video stream widget of an activity page (core-api ui-widgets.md "Video stream"): the live or the still picture of
// a video stream entity, at least 2 x 2 fields, at most one per page (the core checks both). It plays while its page is
// the current one and no fullscreen web view or video stream is open. A tap opens the video stream fullscreen.

import QtQuick 2.15

import Entity.Controller 1.0
import WebView.Controller 1.0

import "qrc:/components" as Components

Item {
    id: videoStreamWidget

    property string entityId
    property QtObject entityObj: EntityController.get(entityId)
    // false: only the still picture of the entity
    property bool live: true
    // "contain" or "cover", empty: the entity's
    property string fit: ""
    // the activity page with the widget is the current one
    property bool pageShown: true

    Connections {
        target: EntityController
        ignoreUnknownSignals: true

        function onEntityLoaded(success, loadedId) {
            if (success && loadedId === videoStreamWidget.entityId) {
                videoStreamWidget.entityObj = EntityController.get(loadedId);
            }
        }
    }

    // without a picture: the icon and the name
    Rectangle {
        anchors.fill: parent
        radius: ui.cornerRadiusSmall
        color: colors.surface

        Column {
            anchors.centerIn: parent
            width: parent.width - 20
            visible: !pageLoader.active

            Components.Icon {
                anchors.horizontalCenter: parent.horizontalCenter
                size: 80
                color: colors.textDisabled
                icon: videoStreamWidget.entityObj ? videoStreamWidget.entityObj.icon : "uc:video"
            }

            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideRight
                color: colors.textSecondary
                font: fonts.prose()
                text: videoStreamWidget.entityObj ? videoStreamWidget.entityObj.name : ""
            }
        }
    }

    Loader {
        id: pageLoader
        anchors.fill: parent
        active: ui.videoAvailable && videoStreamWidget.pageShown && WebViewController.fullscreenEntityId === ""
                && videoStreamWidget.entityObj !== null && videoStreamWidget.entityObj.enabled
                && (videoStreamWidget.live || videoStreamWidget.entityObj.hasStill)
        source: "qrc:/components/VideoStreamPage.qml"

        onLoaded: {
            pageLoader.item.live = videoStreamWidget.live;
            if (videoStreamWidget.fit !== "") {
                pageLoader.item.fit = videoStreamWidget.fit;
            }
            pageLoader.item.buttonsShown = false;
            pageLoader.item.entityObj = Qt.binding(function() { return videoStreamWidget.entityObj; });
        }
    }

    Components.HapticMouseArea {
        anchors.fill: parent
        enabled: videoStreamWidget.entityObj !== null && videoStreamWidget.entityObj.enabled
        onClicked: openWebView(videoStreamWidget.entityId)
    }

    Components.UnavailableMark {
        entityId: videoStreamWidget.entityId
    }
}

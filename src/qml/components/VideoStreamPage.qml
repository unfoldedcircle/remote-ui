// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

// The picture of a video stream entity, for the fullscreen video stream
// (entities/video_stream/deviceclass/Video_stream.qml) and the widget of an activity page (VideoStreamWidget.qml):
// connects while it is shown and the display is on, with the entity's still picture and a spinner until the first
// picture, and says why a stream can't be shown.
//
// Imports UC.Video, which a binary built with CONFIG+=no-webview lacks: load it with a Loader, and only while
// ui.videoAvailable.

import QtQuick 2.15

import Power 1.0
import WebView.Controller 1.0

import UC.Video 1.0

import "qrc:/components" as Components

Item {
    id: videoPage

    // the video stream entity (entity::VideoStream)
    property QtObject entityObj
    property bool shown: true
    // false: only the entity's still picture
    property bool live: true
    property string fit: entityObj ? entityObj.fit : "contain"
    // the failure has Try again (the fullscreen video stream)
    property bool buttonsShown: true

    readonly property bool active: shown && entityObj !== null && entityObj.enabled && Power.windowShown
    readonly property bool playing: video.playbackState === VideoStream.Playing
    readonly property bool failed: failure !== VideoStream.ReasonNone

    readonly property int integrationFailure: -1
    // why the integration delivered no address: a reason of the VideoStream item, or integrationFailure
    property int sourceFailure: VideoStream.ReasonNone
    readonly property int failure: sourceFailure !== VideoStream.ReasonNone
                                   ? sourceFailure
                                   : video.playbackState === VideoStream.Error ? video.reason : VideoStream.ReasonNone
    // the item has the address
    property bool connected: false
    property int sourceRequests: 0
    // the address is the integration's, and was good for a picture: an interrupted stream needs a new one
    property bool renewSource: false

    // Try again was touched
    signal retried()

    // Starts or ends the stream, also for another try after a failure.
    function connectStream() {
        sourceRetry.stop();
        videoPage.connected = false;
        videoPage.sourceFailure = VideoStream.ReasonNone;
        videoPage.sourceRequests = 0;
        videoPage.renewSource = false;

        if (!videoPage.active) {
            return;
        }
        if (videoPage.live && !videoPage.entityObj.hasSource) {
            videoPage.requestSource();
            return;
        }
        video.source = videoPage.live ? videoPage.entityObj.source : videoPage.entityObj.still;
        videoPage.connected = true;
    }

    function requestSource() {
        videoPage.sourceRequests++;
        WebViewController.requestVideoSource(videoPage.entityObj.id);
    }

    // Qt.callLater: once per event loop pass, however many properties change
    onActiveChanged: Qt.callLater(videoPage.connectStream)
    onEntityObjChanged: Qt.callLater(videoPage.connectStream)
    Component.onCompleted: Qt.callLater(videoPage.connectStream)

    Connections {
        target: videoPage.entityObj
        ignoreUnknownSignals: true

        function onSourceChanged() {
            Qt.callLater(videoPage.connectStream);
        }
    }

    Connections {
        target: WebViewController

        function onVideoSourceReceived(entityId, source) {
            if (videoPage.active && !videoPage.connected && entityId === videoPage.entityObj.id) {
                video.source = source;
                videoPage.connected = true;
            }
        }

        function onVideoSourceFailed(entityId, code, errorCode) {
            if (!videoPage.active || videoPage.connected || entityId !== videoPage.entityObj.id) {
                return;
            }
            if (errorCode === "DEVICE_UNREACHABLE") {
                videoPage.sourceFailure = VideoStream.ReasonUnreachable;
            } else if (errorCode === "DEVICE_UNAUTHORIZED") {
                videoPage.sourceFailure = VideoStream.ReasonUnauthorized;
            } else if (code === 503 && videoPage.sourceRequests < 15) {
                // after a wake-up the integration may still be connecting
                sourceRetry.start();
            } else {
                videoPage.sourceFailure = videoPage.integrationFailure;
            }
        }
    }

    Timer {
        id: sourceRetry
        interval: 2000
        onTriggered: videoPage.requestSource()
    }

    VideoStream {
        anchors.fill: parent
        source: videoPage.entityObj ? videoPage.entityObj.still : source
        playing: videoPage.active && videoPage.live && !videoPage.failed && video.sourceSize.width === 0
        fillMode: video.fillMode
    }

    VideoStream {
        id: video
        objectName: "video"
        anchors.fill: parent
        playing: videoPage.connected
        fillMode: videoPage.fit === "cover" ? VideoStream.Cover : VideoStream.Contain

        onPlaybackStateChanged: {
            // not videoPage.playing: that binding may still have the value of the state before
            if (playbackState === VideoStream.Playing) {
                videoPage.renewSource = videoPage.live && !videoPage.entityObj.hasSource;
                videoPage.sourceRequests = 0;
            } else if (videoPage.renewSource && (playbackState === VideoStream.Reconnecting
                                                 || playbackState === VideoStream.Error)) {
                // the address may have been for one connection, or it expired
                videoPage.renewSource = false;
                videoPage.connected = false;
                sourceRetry.start();
            }
        }
    }

    Components.WebViewLoadIndicator {
        anchors.fill: parent
        spinnerShown: videoPage.active && !videoPage.playing && !videoPage.failed
        progress: -1
        failureShown: videoPage.failed
        okHint: videoPage.buttonsShown
        buttonsShown: videoPage.buttonsShown
        failedText: {
            switch (videoPage.failure) {
            case VideoStream.ReasonNone:
                return "";
            case videoPage.integrationFailure:
                //: Video stream entity: the integration did not deliver the address of the stream
                return qsTr("The integration doesn't answer");
            case VideoStream.ReasonUnreachable:
            case VideoStream.ReasonLost:
                //: Video stream entity: no connection to the camera, or it was interrupted
                return qsTr("The camera can't be reached");
            case VideoStream.ReasonUnauthorized:
                //: Video stream entity: the camera refused the login
                return qsTr("Wrong user name, password or token");
            case VideoStream.ReasonCertificate:
                //: Video stream entity: the TLS certificate of the camera was not accepted, for example a self-signed
                //: one
                return qsTr("The certificate is not trusted");
            case VideoStream.ReasonNotFound:
                //: Video stream entity: the camera does not know the address of the stream
                return qsTr("Stream not found");
            case VideoStream.ReasonFormat:
                //: Video stream entity: the remote can't play this type of stream or its picture format
                return qsTr("This stream format isn't supported yet");
            default:
                //: Video stream entity: a fault of the remote itself, not of the camera
                return qsTr("This remote cannot show video streams");
            }
        }

        onRetry: {
            videoPage.retried();
            videoPage.connectStream();
        }
    }
}

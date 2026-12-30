// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

 
import Haptic 1.0
import Config 1.0
import SoundEffects 1.0
import WebView.Controller 1.0

import "qrc:/settings" as Settings
import "qrc:/components" as Components

Settings.Page {
    id: soundPageContent
    scrollTarget: flickable
    initialFocusItem: soundEffectsSwitch

    readonly property bool pageVolumeAvailable: WebViewController.canSetPageVolume()

    Flickable {
        id: flickable
        width: parent.width
        height: parent.height - topNavigation.height
        anchors { top: topNavigation.bottom }
        contentWidth: content.width; contentHeight: content.height
        clip: true

        maximumFlickVelocity: 6000
        flickDeceleration: 1000
        boundsBehavior: Flickable.StopAtBounds

        Behavior on contentY {
            NumberAnimation { duration: 300 }
        }

        ColumnLayout {
            id: content
            spacing: 0
            width: parent.width
            anchors.horizontalCenter: parent.horizontalCenter

            /** SOUND EFFECTS **/
            Components.SettingRow {
                title: qsTr("Sound effects")

                Components.Switch {
                    id: soundEffectsSwitch
                    objectName: "soundEffectsSwitch"
                    icon: "uc:check"
                    checked: Config.soundEnabled
                    trigger: function() {
                        Config.soundEnabled = !Config.soundEnabled;
                    }

                    /** KEYBOARD NAVIGATION **/
                    KeyNavigation.down: soundEffectsVolumeSlider
                    highlight: activeFocus && ui.keyNavigationActive
                }
            }

            /** SOUND EFFECTS VOLUME **/
            Components.SettingRow {
                title: qsTr("Sound effects volume")
                controlBelow: true

                Components.Slider {
                    id: soundEffectsVolumeSlider
                    objectName: "soundEffectsVolumeSlider"
                    height: 60
                    from: 0
                    to: 100
                    stepSize: 1
                    value: Config.soundVolume
                    live: true

                    onUserInteractionEnded: {
                        Config.soundVolume = value;
                        SoundEffects.play(SoundEffects.Click);
                    }

                    /** KEYBOARD NAVIGATION **/
                    KeyNavigation.up: soundEffectsSwitch
                    KeyNavigation.down: speechVolumeSlider
                    highlight: activeFocus && ui.keyNavigationActive
                }
            }

            /** SPEECH VOLUME **/
            Components.SettingRow {
                // hidden with a core without the setting; the d-pad passes over it
                visible: Config.speechVolumeSupported
                //: Sound settings: slider of the volume of the spoken answers of a voice assistant
                title: qsTr("Speech volume")
                controlBelow: true

                Components.Slider {
                    id: speechVolumeSlider
                    objectName: "speechVolumeSlider"
                    height: 60
                    from: 0
                    to: 100
                    stepSize: 1
                    value: Config.speechVolume
                    live: true

                    onUserInteractionEnded: Config.speechVolume = value

                    /** KEYBOARD NAVIGATION **/
                    KeyNavigation.up: soundEffectsVolumeSlider
                    KeyNavigation.down: webPageVolumeSlider
                    highlight: activeFocus && ui.keyNavigationActive
                }
            }

            /** WEB PAGE VOLUME **/
            Components.SettingRow {
                // hidden with a core without the setting or a firmware whose web view has no page volume
                visible: Config.webviewVolumeSupported && soundPageContent.pageVolumeAvailable
                //: Sound settings: slider of the volume of the sound that web pages play
                title: qsTr("Web page volume")
                controlBelow: true

                Components.Slider {
                    id: webPageVolumeSlider
                    objectName: "webPageVolumeSlider"
                    height: 60
                    from: 0
                    to: 100
                    stepSize: 1
                    value: Config.webviewVolume
                    live: true

                    onUserInteractionEnded: Config.webviewVolume = value

                    /** KEYBOARD NAVIGATION **/
                    KeyNavigation.up: speechVolumeSlider
                    KeyNavigation.down: buttonBacklightSwitch
                    highlight: activeFocus && ui.keyNavigationActive
                }
            }

            /** HAPTIC FEEDBACK **/
            Components.SettingRow {
                showDivider: false
                title: qsTr("Haptic feedback")

                Components.Switch {
                    id: buttonBacklightSwitch
                    objectName: "buttonBacklightSwitch"
                    icon: "uc:check"
                    checked: Config.hapticEnabled
                    trigger: function() {
                        Config.hapticEnabled = !Config.hapticEnabled;
                    }

                    /** KEYBOARD NAVIGATION **/
                    KeyNavigation.up: webPageVolumeSlider
                    highlight: activeFocus && ui.keyNavigationActive
                }
            }
        }
    }
}

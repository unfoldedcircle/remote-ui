// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

// The numeric keypad of an IPv4 address field (docs/design-system.md, "Numeric keypad"): the digits, ".", backspace,
// "Next" and hide, selected for a field with Qt.ImhFormattedNumbersOnly. Every locale folder has a numbers.fallback
// marker, so all languages get this layout. The limits of an address (three dots, 255) are the field's validator.
//
// Above the keys, the quick picks of the field the IP settings edit (IpSettings.quickPicks): a pick replaces the
// value of the field in the keyboard overlay. "Use gateway" is offered for an empty field only.

import QtQuick 2.15
import QtQuick.VirtualKeyboard 2.3
import QtQuick.VirtualKeyboard.Styles 2.3

import IpSettings 1.0

KeyboardLayout {
    id: numbersLayout
    inputMode: InputEngine.InputMode.Numeric
    keyWeight: 160

    readonly property string currentText: InputContext.inputItem && InputContext.inputItem.text !== undefined
                                          ? InputContext.inputItem.text : ""
    readonly property var picks: IpSettings.quickPicks.filter(function(pick) {
        return !pick.emptyOnly || numbersLayout.currentText === "";
    })

    // a pick is longer than a digit: its label wraps in the caption role instead of the key font
    Component {
        id: pickPanel

        KeyPanel {
            Rectangle {
                anchors.fill: parent
                anchors.margins: 2
                radius: ui.cornerRadiusSmall
                color: control && control.pressed ? colors.textPrimary : colors.bg

                Text {
                    anchors.fill: parent
                    anchors.margins: 4
                    // "255.255.255.0 · /24" breaks before the prefix length, not inside the address
                    text: control ? control.displayText.replace(" · ", "\n") : ""
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    color: control && control.pressed ? colors.bg : colors.textPrimary
                    font: fonts.caption()
                }
            }
        }
    }

    KeyboardRow {
        visible: numbersLayout.picks.length > 0

        Repeater {
            model: numbersLayout.picks

            Key {
                displayText: modelData.label
                showPreview: false
                keyPanelDelegate: pickPanel
                onClicked: {
                    if (InputContext.inputItem) {
                        InputContext.inputItem.text = modelData.value;
                    }
                }
            }
        }
    }

    KeyboardRow {
        Key { key: Qt.Key_1; text: "1" }
        Key { key: Qt.Key_2; text: "2" }
        Key { key: Qt.Key_3; text: "3" }
        BackspaceKey {}
    }
    KeyboardRow {
        Key { key: Qt.Key_4; text: "4" }
        Key { key: Qt.Key_5; text: "5" }
        Key { key: Qt.Key_6; text: "6" }
        Key { key: Qt.Key_Period; text: "." }
    }
    KeyboardRow {
        Key { key: Qt.Key_7; text: "7" }
        Key { key: Qt.Key_8; text: "8" }
        Key { key: Qt.Key_9; text: "9" }
        // Return: the keyboard overlay moves to the next field of the form (InputField.nextField)
        Key {
            key: Qt.Key_Return
            text: "\n"
            //: Key of the numeric on-screen keypad: continue with the next field of the form
            displayText: qsTr("Next")
            showPreview: false
        }
    }
    KeyboardRow {
        FillerKey {}
        Key { key: Qt.Key_0; text: "0" }
        FillerKey {}
        HideKeyboardKey {
            onClicked: root.keyboard.hide();
        }
    }
}

// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick 2.15
import QtQuick.VirtualKeyboard 2.3

KeyboardLayout {
    inputMode: InputEngine.InputMode.Latin
    keyWeight: 160

    KeyboardRow {
        SymbolModeKey { weight: 100 }
        BackspaceKey {}
    }

    KeyboardRow {
        Key {
            key: Qt.Key_1
            text: "1"
        }
        Key {
            key: Qt.Key_2
            text: "2"
        }
        Key {
            key: Qt.Key_3
            text: "3"
        }
        Key {
            key: Qt.Key_4
            text: "4"
        }
        Key {
            key: Qt.Key_5
            text: "5"
        }
        Key {
            key: Qt.Key_6
            text: "6"
        }
        Key {
            key: Qt.Key_7
            text: "7"
        }
        Key {
            key: Qt.Key_8
            text: "8"
        }
        Key {
            key: Qt.Key_9
            text: "9"
        }
        Key {
            key: Qt.Key_0
            text: "0"
        }
    }
    KeyboardRow {
        Key {
            key: Qt.Key_Q
            text: "q"
        }
        Key {
            key: Qt.Key_W
            text: "w"
        }
        Key {
            key: Qt.Key_E
            text: "e"
            alternativeKeys: "é"
        }
        Key {
            key: Qt.Key_R
            text: "r"
            alternativeKeys: "ŕ"
        }
        Key {
            key: Qt.Key_T
            text: "t"
            alternativeKeys: "ť"
        }
        Key {
            key: Qt.Key_Z
            text: "z"
            alternativeKeys: "ž"
        }
        Key {
            key: Qt.Key_U
            text: "u"
            alternativeKeys: "ú"
        }
        Key {
            key: Qt.Key_I
            text: "i"
            alternativeKeys: "í"
        }
        Key {
            key: Qt.Key_O
            text: "o"
            alternativeKeys: "óôö"
        }
        Key {
            key: Qt.Key_P
            text: "p"
        }
    }
    KeyboardRow {
        Key {
            key: Qt.Key_A
            text: "a"
            alternativeKeys: "áä"
        }
        Key {
            key: Qt.Key_S
            text: "s"
            alternativeKeys: "š"
        }
        Key {
            key: Qt.Key_D
            text: "d"
            alternativeKeys: "ď"
        }
        Key {
            key: Qt.Key_F
            text: "f"
        }
        Key {
            key: Qt.Key_G
            text: "g"
        }
        Key {
            key: Qt.Key_H
            text: "h"
        }
        Key {
            key: Qt.Key_J
            text: "j"
        }
        Key {
            key: Qt.Key_K
            text: "k"
        }
        Key {
            key: Qt.Key_L
            text: "l"
            alternativeKeys: "ľĺ"
        }
    }
    KeyboardRow {
        Key {
            key: Qt.Key_Y
            text: "y"
            alternativeKeys: "ý"
        }
        Key {
            key: Qt.Key_X
            text: "x"
        }
        Key {
            key: Qt.Key_C
            text: "c"
            alternativeKeys: "č"
        }
        Key {
            key: Qt.Key_V
            text: "v"
        }
        Key {
            key: Qt.Key_B
            text: "b"
        }
        Key {
            key: Qt.Key_N
            text: "n"
            alternativeKeys: "ň"
        }
        Key {
            key: Qt.Key_M
            text: "m"
        }
    }
    KeyboardRow {
        ShiftKey {
            weight: 160
        }
        Key {
            text: " "
            displayText: "Space"
            repeat: true
            showPreview: false
            key: Qt.Key_Space
            weight: 300
        }
        HideKeyboardKey {
            onClicked: root.keyboard.hide();
        }
    }
}

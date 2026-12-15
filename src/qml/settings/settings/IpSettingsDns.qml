// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

// Settings > Wifi & Bluetooth > IP settings > DNS servers (openspec network-ip-settings, "DNS servers page"): a switch
// "Automatic" and, while it is off, one to three DNS servers in order of preference. With a static address the switch is
// off and cannot be changed: the list is the one of the static configuration. A form like the IP settings page:
// "Cancel" shows the stored servers again, "Save" asks "Reconnect WiFi?" and sends them, BACK closes the page without
// saving (done()). Saved, the page closes.

import QtQuick 2.15
import QtQuick.Layouts 1.15

import IpSettings 1.0
import Wifi 1.0

import "qrc:/settings" as Settings
import "qrc:/components" as Components

Settings.Page {
    id: dnsPage
    scrollTarget: flickable
    initialFocusItem: automaticSwitch.enabled ? automaticSwitch : (chain.length > 0 ? chain[0] : null)

    signal done()

    readonly property bool listShown: !IpSettings.dnsAutomatic

    readonly property var chain: {
        let items = [automaticSwitch];
        if (listShown) {
            for (let i = 0; i < dnsRepeater.count; i++) {
                const entry = dnsRepeater.itemAt(i);
                if (entry) {
                    items.push(entry.focusItem, entry.removeButton);
                }
            }
            items.push(addButton);
        }
        items.push(cancelButton);
        return items.filter(function(item) { return item && item.visible && item.enabled; });
    }

    function after(item) {
        const i = chain.indexOf(item);
        return i >= 0 && i + 1 < chain.length ? chain[i + 1] : null;
    }

    function before(item) {
        const i = chain.indexOf(item);
        return i > 0 ? chain[i - 1] : null;
    }

    function removeDnsServer(index) {
        IpSettings.removeEntry("dns", index);
        Qt.callLater(function() {
            const entry = dnsRepeater.itemAt(Math.max(0, Math.min(index - 1, dnsRepeater.count - 1)));
            if (entry) {
                entry.focusItem.forceActiveFocus();
            }
        });
    }

    function save() {
        if (IpSettings.needsReconnectConfirmation(IpSettings.Dns)) {
            dialog.show();
        } else {
            IpSettings.save(IpSettings.Dns);
        }
    }

    Connections {
        target: IpSettings

        function onSaved(page) {
            if (page === IpSettings.Dns) {
                dnsPage.done();
            }
        }
    }

    Component.onCompleted: {
        IpSettings.reset(IpSettings.Dns);
        dnsPage.topNavigation.goBack = function() {
            dnsPage.done();
        };
        dnsPage.buttonNavigation.extendDefaultConfig({
            "BACK": {
                "pressed": function() {
                    dnsPage.done();
                }
            }
        });
    }

    Rectangle {
        anchors.fill: parent
        z: -1
        color: colors.bg

        MouseArea {
            anchors.fill: parent
        }
    }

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

            Text {
                Layout.fillWidth: true
                Layout.leftMargin: 20; Layout.rightMargin: 20; Layout.bottomMargin: 14
                visible: IpSettings.blocked
                wrapMode: Text.WordWrap
                color: colors.orange
                //: IP settings: shown while another change (e.g. from the web configurator) is applied
                text: qsTr("A change of the IP settings is being applied. The settings can be changed again when it is done.")
                font: fonts.help()
            }

            Components.SettingRow {
                //: IP settings, DNS servers: switch, the DNS servers of the DHCP server are used
                title: qsTr("Automatic")
                help: IpSettings.storedMode === "STATIC"
                      //: IP settings, DNS servers: help of the "Automatic" switch with a static IP address
                      ? qsTr("With a static IP address the DNS servers below are used.")
                      //: IP settings, DNS servers: help of the "Automatic" switch
                      : qsTr("Uses the DNS servers the DHCP server announces. Turn it off to set up to three servers.")

                Components.Switch {
                    id: automaticSwitch
                    icon: "uc:check"
                    checked: IpSettings.dnsAutomatic
                    enabled: IpSettings.storedMode !== "STATIC" && !IpSettings.blocked
                             && IpSettings.state === IpSettings.Idle
                    trigger: function() {
                        IpSettings.setDnsAutomatic(!IpSettings.dnsAutomatic);
                    }

                    KeyNavigation.down: dnsPage.after(automaticSwitch)
                    highlight: activeFocus && ui.keyNavigationActive
                }
            }

            Column {
                Layout.fillWidth: true
                Layout.leftMargin: 20; Layout.rightMargin: 20; Layout.topMargin: 14
                visible: dnsPage.listShown
                enabled: !IpSettings.blocked && IpSettings.state === IpSettings.Idle
                spacing: 20

                Text {
                    width: parent.width
                    wrapMode: Text.WordWrap
                    color: colors.textSecondary
                    //: IP settings, DNS servers: above the list of manual DNS servers
                    text: qsTr("In order of preference.")
                    font: fonts.help()
                }

                Repeater {
                    id: dnsRepeater
                    // by count: a model of the values would rebuild the fields, and lose the focus, on every change
                    model: IpSettings.dnsList.length

                    IpSettingsField {
                        id: dnsField
                        field: "dns." + index
                        value: IpSettings.dnsList[index] !== undefined ? IpSettings.dnsList[index] : ""
                        //: IP settings: field of a DNS server. %1 is its position in the list, 1 to 3
                        label: qsTr("DNS server %1").arg(index + 1)
                        placeholderText: "9.9.9.9"
                        removable: IpSettings.dnsList.length > 1
                        navUp: dnsPage.before(dnsField.focusItem)
                        navDown: dnsPage.after(dnsField.removable ? dnsField.removeButton : dnsField.focusItem)
                        nextField: index + 1 < dnsRepeater.count ? dnsRepeater.itemAt(index + 1) : null
                        onRemoveRequested: dnsPage.removeDnsServer(index)
                    }
                }

                Components.Button {
                    id: addButton
                    width: parent.width
                    visible: IpSettings.dnsList, IpSettings.canAdd("dns")
                    variant: "secondary"
                    //: IP settings: adds a field for one more DNS server
                    text: qsTr("Add DNS server")
                    trigger: function() {
                        IpSettings.addEntry("dns");
                        Qt.callLater(function() {
                            const entry = dnsRepeater.itemAt(dnsRepeater.count - 1);
                            if (entry) {
                                entry.focusItem.forceActiveFocus();
                            }
                        });
                    }

                    KeyNavigation.up: dnsPage.before(addButton)
                    KeyNavigation.down: dnsPage.after(addButton)
                }
            }

            Row {
                id: buttonRow
                Layout.fillWidth: true
                Layout.leftMargin: 20; Layout.rightMargin: 20; Layout.topMargin: 20; Layout.bottomMargin: 20
                spacing: 20

                Components.Button {
                    id: cancelButton
                    width: (buttonRow.width - buttonRow.spacing) / 2
                    variant: "secondary"
                    text: qsTr("Cancel")
                    trigger: function() {
                        IpSettings.reset(IpSettings.Dns);
                    }

                    KeyNavigation.up: dnsPage.before(cancelButton)
                    KeyNavigation.right: saveButton
                }

                Components.Button {
                    id: saveButton
                    width: (buttonRow.width - buttonRow.spacing) / 2
                    enabled: IpSettings.dnsSavable
                    // a disabled control loses the focus (while saving, and when nothing is left to save): hand it on
                    onEnabledChanged: {
                        if (!enabled && !dialog.opened && dnsPage.buttonNavigation.lastFocusItem === saveButton) {
                            Qt.callLater(function() {
                                const target = cancelButton;
                                if (target && target.visible) {
                                    target.forceActiveFocus();
                                }
                            });
                        }
                    }
                    //: IP settings: button that saves the settings
                    text: qsTr("Save")
                    trigger: function() {
                        dnsPage.save();
                    }

                    KeyNavigation.up: dnsPage.before(cancelButton)
                    KeyNavigation.left: cancelButton
                }
            }
        }
    }

    IpSettingsDialog {
        id: dialog
        //: IP settings: question before saving DNS servers, the search domain or IPv6
        title: qsTr("Reconnect WiFi?")
        //: IP settings: text of the question "Reconnect WiFi?"
        message: qsTr("Saving briefly reconnects WiFi. With DHCP the remote asks for its address again.")
        secondaryText: qsTr("Cancel")
        //: IP settings: button that saves the settings
        primaryText: qsTr("Save")

        onPrimary: IpSettings.save(IpSettings.Dns)
    }
}

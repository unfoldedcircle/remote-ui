// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

// Settings > Wifi & Bluetooth > IP settings > Advanced (openspec network-ip-settings, "Advanced page"): up to two time
// servers, one search domain and IPv6. A longer list the core stores is shown in full, and nothing can be added until it
// is shorter than the page offers. Where the remote cannot switch IPv6 off, IPv6 is a read-only "Automatic". A form like
// the IP settings page: "Cancel" shows the stored values again, "Save" sends them (asking "Reconnect WiFi?" for the
// search domain and IPv6), BACK closes the page without saving (done()). Saved, the page closes.

import QtQuick 2.15
import QtQuick.Layouts 1.15

import IpSettings 1.0

import "qrc:/settings" as Settings
import "qrc:/components" as Components

Settings.Page {
    id: advancedPage
    scrollTarget: flickable
    initialFocusItem: chain.length > 0 ? chain[0] : null

    signal done()

    readonly property var chain: {
        let items = [];
        for (let i = 0; i < ntpRepeater.count; i++) {
            const entry = ntpRepeater.itemAt(i);
            if (entry) {
                items.push(entry.focusItem, entry.removeButton);
            }
        }
        items.push(addNtpButton);
        for (let j = 0; j < searchRepeater.count; j++) {
            const entry = searchRepeater.itemAt(j);
            if (entry) {
                items.push(entry.focusItem, entry.removeButton);
            }
        }
        items.push(addSearchButton, ipv6Switch, cancelButton);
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

    // after a removal the entry above takes the focus, or the add button of the list
    function removeEntry(list, repeater, addButton, index) {
        IpSettings.removeEntry(list, index);
        Qt.callLater(function() {
            const entry = repeater.count > 0 ? repeater.itemAt(Math.max(0, Math.min(index - 1, repeater.count - 1)))
                                             : null;
            if (entry) {
                entry.focusItem.forceActiveFocus();
            } else if (addButton.visible) {
                addButton.forceActiveFocus();
            }
        });
    }

    function addEntry(list, repeater) {
        IpSettings.addEntry(list);
        Qt.callLater(function() {
            const entry = repeater.itemAt(repeater.count - 1);
            if (entry) {
                entry.focusItem.forceActiveFocus();
            }
        });
    }

    function save() {
        if (IpSettings.needsReconnectConfirmation(IpSettings.Advanced)) {
            dialog.show();
        } else {
            IpSettings.save(IpSettings.Advanced);
        }
    }

    Connections {
        target: IpSettings

        function onSaved(page) {
            if (page === IpSettings.Advanced) {
                advancedPage.done();
            }
        }
    }

    Component.onCompleted: {
        IpSettings.reset(IpSettings.Advanced);
        advancedPage.topNavigation.goBack = function() {
            advancedPage.done();
        };
        advancedPage.buttonNavigation.extendDefaultConfig({
            "BACK": {
                "pressed": function() {
                    advancedPage.done();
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

            /** TIME SERVERS **/
            Column {
                Layout.fillWidth: true
                Layout.leftMargin: 20; Layout.rightMargin: 20; Layout.bottomMargin: 20
                enabled: !IpSettings.blocked && IpSettings.state === IpSettings.Idle
                spacing: 20

                Text {
                    width: parent.width
                    wrapMode: Text.WordWrap
                    color: colors.textPrimary
                    //: IP settings, Advanced: heading of the time servers (NTP)
                    text: qsTr("Time servers")
                    font: fonts.heading()
                }

                Text {
                    width: parent.width
                    wrapMode: Text.WordWrap
                    color: colors.textSecondary
                    //: IP settings, Advanced: help of the time servers
                    text: qsTr("Tried first, before the time servers of the DHCP server. An IPv4 address or a host name.")
                    font: fonts.help()
                }

                Repeater {
                    id: ntpRepeater
                    model: IpSettings.ntpServers.length

                    IpSettingsField {
                        id: ntpField
                        field: "ntp." + index
                        value: IpSettings.ntpServers[index] !== undefined ? IpSettings.ntpServers[index] : ""
                        numeric: false
                        //: IP settings, Advanced: field of a time server. %1 is its position in the list
                        label: qsTr("Time server %1").arg(index + 1)
                        placeholderText: "pool.ntp.org"
                        removable: true
                        navUp: advancedPage.before(ntpField.focusItem)
                        navDown: advancedPage.after(ntpField.removeButton)
                        onRemoveRequested: advancedPage.removeEntry("ntp", ntpRepeater, addNtpButton, index)
                    }
                }

                Components.Button {
                    id: addNtpButton
                    width: parent.width
                    visible: IpSettings.ntpServers, IpSettings.canAdd("ntp")
                    variant: "secondary"
                    //: IP settings, Advanced: adds a field for a time server
                    text: qsTr("Add time server")
                    trigger: function() {
                        advancedPage.addEntry("ntp", ntpRepeater);
                    }

                    KeyNavigation.up: advancedPage.before(addNtpButton)
                    KeyNavigation.down: advancedPage.after(addNtpButton)
                }
            }

            Components.Divider {}

            /** SEARCH DOMAIN **/
            Column {
                Layout.fillWidth: true
                Layout.leftMargin: 20; Layout.rightMargin: 20; Layout.topMargin: 14; Layout.bottomMargin: 20
                enabled: !IpSettings.blocked && IpSettings.state === IpSettings.Idle
                spacing: 20

                Text {
                    width: parent.width
                    wrapMode: Text.WordWrap
                    color: colors.textPrimary
                    //: IP settings, Advanced: heading of the DNS search domain
                    text: qsTr("Search domain")
                    font: fonts.heading()
                }

                Text {
                    width: parent.width
                    wrapMode: Text.WordWrap
                    color: colors.textSecondary
                    //: IP settings, Advanced: help of the search domain. "avr" and "avr.lan" are examples of host names
                    text: qsTr("A name without a dot is also looked up in this domain, for example “avr” as “avr.lan”.")
                    font: fonts.help()
                }

                Repeater {
                    id: searchRepeater
                    model: IpSettings.searchDomains.length

                    IpSettingsField {
                        id: searchField
                        field: "search." + index
                        value: IpSettings.searchDomains[index] !== undefined ? IpSettings.searchDomains[index] : ""
                        numeric: false
                        //: IP settings, Advanced: field of the search domain
                        label: qsTr("Search domain")
                        placeholderText: "lan"
                        removable: true
                        navUp: advancedPage.before(searchField.focusItem)
                        navDown: advancedPage.after(searchField.removeButton)
                        onRemoveRequested: advancedPage.removeEntry("search", searchRepeater, addSearchButton, index)
                    }
                }

                Components.Button {
                    id: addSearchButton
                    width: parent.width
                    visible: IpSettings.searchDomains, IpSettings.canAdd("search")
                    variant: "secondary"
                    //: IP settings, Advanced: adds the field of the search domain
                    text: qsTr("Add search domain")
                    trigger: function() {
                        advancedPage.addEntry("search", searchRepeater);
                    }

                    KeyNavigation.up: advancedPage.before(addSearchButton)
                    KeyNavigation.down: advancedPage.after(addSearchButton)
                }
            }

            Components.Divider {}

            /** IPV6 **/
            Components.SettingRow {
                //: IP settings, Advanced: the IPv6 switch
                title: qsTr("IPv6")
                visible: IpSettings.ipv6Switchable
                //: IP settings, Advanced: help of the IPv6 switch
                help: qsTr("Addresses from the router. Turn it off on a network where IPv6 causes problems.")

                Components.Switch {
                    id: ipv6Switch
                    icon: "uc:check"
                    checked: IpSettings.ipv6Enabled
                    enabled: !IpSettings.blocked && IpSettings.state === IpSettings.Idle
                    trigger: function() {
                        IpSettings.setIpv6Enabled(!IpSettings.ipv6Enabled);
                    }

                    KeyNavigation.up: advancedPage.before(ipv6Switch)
                    KeyNavigation.down: advancedPage.after(ipv6Switch)
                    highlight: activeFocus && ui.keyNavigationActive
                }
            }

            Components.KeyValueRow {
                visible: !IpSettings.ipv6Switchable
                //: IP settings, Advanced: key of the IPv6 setting where it cannot be switched off
                key: qsTr("IPv6")
                //: IP settings, Advanced: IPv6 cannot be switched off on this remote
                value: qsTr("Automatic")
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
                        IpSettings.reset(IpSettings.Advanced);
                    }

                    KeyNavigation.up: advancedPage.before(cancelButton)
                    KeyNavigation.right: saveButton
                }

                Components.Button {
                    id: saveButton
                    width: (buttonRow.width - buttonRow.spacing) / 2
                    enabled: IpSettings.advancedSavable
                    // a disabled control loses the focus (while saving, and when nothing is left to save): hand it on
                    onEnabledChanged: {
                        if (!enabled && !dialog.opened && advancedPage.buttonNavigation.lastFocusItem === saveButton) {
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
                        advancedPage.save();
                    }

                    KeyNavigation.up: advancedPage.before(cancelButton)
                    KeyNavigation.left: cancelButton
                }
            }
        }
    }

    IpSettingsDialog {
        id: dialog
        //: IP settings: question before saving the search domain or IPv6
        title: qsTr("Reconnect WiFi?")
        //: IP settings: text of the question "Reconnect WiFi?"
        message: qsTr("Saving briefly reconnects WiFi. With DHCP the remote asks for its address again.")
        secondaryText: qsTr("Cancel")
        //: IP settings: button that saves the settings
        primaryText: qsTr("Save")

        onPrimary: IpSettings.save(IpSettings.Advanced)
    }
}

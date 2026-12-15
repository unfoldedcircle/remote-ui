// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

// Settings > Wifi & Bluetooth > IP settings (openspec network-ip-settings, ADR 0024): the mode as two options, the static
// form, the IPv4 values in effect, and the rows of the DNS servers and the advanced settings, which open pages of their
// own over this one. The page is a form: nothing is sent before "Save", "Cancel" shows the stored configuration again,
// BACK closes the page without saving. The form state, its rules and the change that is applied are IpSettings (C++).
//
// Opened by Wifi.qml over the whole screen; BACK and the arrow of its title bar close it (done()). The page uses the QML
// focus chain (ADR 0007): `chain` lists the controls in their order on the page, without the hidden and disabled ones,
// and every control links to its neighbours in it.

import QtQuick 2.15
import QtQuick.Layouts 1.15

import Config 1.0
import IpSettings 1.0
import Wifi 1.0

import "qrc:/settings" as Settings
import "qrc:/components" as Components

Settings.Page {
    id: ipSettingsPage
    scrollTarget: flickable
    initialFocusItem: dhcpOption

    signal done()

    property Item subPageRow: null
    // what the dialog asks: "reconnect", "failed", "force" (after a failure), "forceInUse" (address in use), "applied"
    property string dialogMode: ""

    readonly property var ipv4: Wifi.ipv4
    readonly property bool formShown: IpSettings.mode === "STATIC"
    readonly property bool buttonsShown: formShown || IpSettings.mode !== IpSettings.storedMode

    // the controls in their order on the page (docs/key-navigation.md, idiom a)
    readonly property var chain: {
        let items = [dhcpOption, staticOption];
        if (formShown) {
            items.push(useCurrentButton, addressField.focusItem, useAnywayButton, netmaskField.focusItem,
                       gatewayField.focusItem);
            for (let i = 0; i < dnsRepeater.count; i++) {
                const entry = dnsRepeater.itemAt(i);
                if (entry) {
                    items.push(entry.focusItem, entry.removeButton);
                }
            }
            items.push(addDnsButton);
        }
        items.push(cancelButton, dnsRow, advancedRow);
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

    function modeName(mode) {
        switch (mode) {
        //: IP settings: the mode of the IPv4 configuration, the address comes from the DHCP server of the network
        case "DHCP": return qsTr("DHCP");
        //: IP settings: the mode of the IPv4 configuration, a fixed address entered by the user
        case "STATIC": return qsTr("Static");
        default: return mode;
        }
    }

    function openSubPage(row, source) {
        ipSettingsPage.subPageRow = row;
        subPageLoader.setSource(source, { topNavigationText: Qt.binding(function() { return row.text; }) });
    }

    function save() {
        if (IpSettings.needsReconnectConfirmation(IpSettings.Main)) {
            showDialog("reconnect");
        } else {
            IpSettings.save(IpSettings.Main);
        }
    }

    function removeDnsServer(index) {
        IpSettings.removeEntry("formDns", index);
        // the entry above takes the focus, or the first one
        Qt.callLater(function() {
            const entry = dnsRepeater.itemAt(Math.max(0, Math.min(index - 1, dnsRepeater.count - 1)));
            if (entry) {
                entry.focusItem.forceActiveFocus();
            }
        });
    }

    function failureMessage(reason) {
        switch (reason) {
        case "GATEWAY_UNREACHABLE":
            //: IP settings, "Not applied": why a change of the IP address was undone
            return qsTr("The gateway did not answer from the new address. The previous settings are active again.");
        case "ADDRESS_NOT_CONFIGURED":
            //: IP settings, "Not applied": why a change of the IP address was undone
            return qsTr("The new address could not be set up on the WiFi interface. The previous settings are active again.");
        default:
            //: IP settings, "Not applied": a system error or an unknown reason; a support bundle is created in the web configurator
            return qsTr("The remote could not apply the settings. The previous settings are active again. If this happens again, create a support bundle in the web configurator.");
        }
    }

    // the address of the applied change: the static one, or the one the DHCP server gave ("" until it is known)
    function appliedAddress() {
        if (IpSettings.changeMode === "STATIC") {
            return IpSettings.changeAddress;
        }
        return ipSettingsPage.ipv4.address !== undefined ? ipSettingsPage.ipv4.address : "";
    }

    function appliedMessage() {
        const address = appliedAddress();
        if (address === "") {
            //: IP settings, applied screen with DHCP before the remote got its address
            return qsTr("The remote asks the DHCP server for its address. It is shown under the current values.");
        }
        const url = Config.webConfiguratorUrl(address, true);
        return IpSettings.previousAddress !== "" && IpSettings.previousAddress !== address
                //: IP settings, applied screen. %1 is the previous IP address, %2 the address of the web configurator
                ? qsTr("Integrations, docks and other systems that used %1 need the new address. Web configurator: %2").arg(IpSettings.previousAddress).arg(url)
                //: IP settings, applied screen. %1 is the address of the web configurator
                : qsTr("Integrations, docks and other systems that use the remote need this address. Web configurator: %1").arg(url);
    }

    function showDialog(mode) {
        ipSettingsPage.dialogMode = mode;
        switch (mode) {
        case "reconnect":
            //: IP settings: question before saving DNS servers, the search domain or IPv6
            dialog.title = qsTr("Reconnect WiFi?");
            //: IP settings: text of the question "Reconnect WiFi?"
            dialog.message = qsTr("Saving briefly reconnects WiFi. With DHCP the remote asks for its address again.");
            dialog.value = "";
            dialog.secondaryText = qsTr("Cancel");
            //: IP settings: button that saves the settings
            dialog.primaryText = qsTr("Save");
            dialog.primaryVariant = "primary";
            dialog.startOnSecondary = false;
            dialog.autoCloseMs = 0;
            break;
        case "failed":
            //: IP settings: title of the warning that a change of the IP address was undone by the remote
            dialog.title = qsTr("Not applied");
            dialog.message = failureMessage(IpSettings.failureReason);
            dialog.value = "";
            //: IP settings, "Not applied": apply the settings without the check of the remote
            dialog.secondaryText = IpSettings.canForce ? qsTr("Apply anyway") : "";
            //: IP settings, "Not applied": return to the form with the values that were not applied
            dialog.primaryText = qsTr("Edit");
            dialog.primaryVariant = "primary";
            dialog.startOnSecondary = false;
            dialog.autoCloseMs = 0;
            break;
        case "force":
        case "forceInUse":
            //: IP settings: question before the settings are applied without the check of the remote
            dialog.title = qsTr("Apply without checking?");
            //: IP settings: text of the question "Apply without checking?"
            dialog.message = qsTr("The remote uses these settings without checking them and does not go back to the previous ones. If they are wrong, the remote cannot be reached over the network until you change them here on the remote.");
            dialog.value = "";
            dialog.secondaryText = qsTr("Cancel");
            //: IP settings, "Apply without checking?": confirms
            dialog.primaryText = qsTr("Apply");
            dialog.primaryVariant = "destructive";
            dialog.startOnSecondary = true;
            dialog.autoCloseMs = 0;
            break;
        case "applied":
            //: IP settings: title of the screen after a static IP address was applied
            dialog.title = IpSettings.changeMode === "STATIC" ? qsTr("Static IP active")
                                                                 //: IP settings: title of the screen after the remote returned to DHCP
                                                                 : qsTr("DHCP active");
            // with DHCP the address arrives a moment after the outcome (network_change): the screen follows it
            dialog.value = Qt.binding(appliedAddress);
            dialog.message = Qt.binding(appliedMessage);
            dialog.secondaryText = "";
            dialog.primaryText = "";
            dialog.startOnSecondary = false;
            dialog.autoCloseMs = 3000;
            break;
        default:
            return;
        }
        dialog.show();
    }

    // the change of the address: the applying screen until the core reports the outcome (design D7)
    readonly property int ipState: IpSettings.state
    onIpStateChanged: {
        switch (ipState) {
        case IpSettings.Applying:
            //: IP settings: title of the wait while the remote applies a new IP address
            loading.title = qsTr("Applying IP settings");
            loading.message = IpSettings.changeMode === "STATIC"
                    //: IP settings, wait while applying. %1 is the gateway, %2 the new IP address of the remote
                    ? qsTr("Checking that the gateway %1 answers from %2. This takes up to 10 seconds.").arg(IpSettings.changeGateway).arg(IpSettings.changeAddress)
                    //: IP settings, wait while the remote returns to DHCP
                    : qsTr("Requesting an address from the DHCP server. This takes up to 10 seconds.");
            loading.start();
            break;
        case IpSettings.Applied:
            loading.stop();
            showDialog("applied");
            break;
        case IpSettings.Failed:
            loading.stop();
            showDialog("failed");
            break;
        default:
            break;
        }
    }

    Component.onCompleted: {
        IpSettings.reset(IpSettings.Main);
        Wifi.getWifiStatus();
        ipSettingsPage.topNavigation.goBack = function() {
            ipSettingsPage.done();
        };
        ipSettingsPage.buttonNavigation.extendDefaultConfig({
            "BACK": {
                "pressed": function() {
                    ipSettingsPage.done();
                }
            }
        });
    }

    Component.onDestruction: IpSettings.activeField = ""

    // Opaque, below everything of the page: it lies over the Wifi & Bluetooth page. Touches that no control takes end
    // here.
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
                wrapMode: Text.WordWrap
                color: colors.textSecondary
                //: IP settings: the settings belong to the remote, not to one WiFi network
                text: qsTr("These settings apply to the remote on every saved WiFi network.")
                font: fonts.help()
            }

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

            Components.MenuRow {
                id: dhcpOption
                //: IP settings: option, the remote gets its address from the DHCP server
                text: qsTr("Automatic (DHCP)")
                checked: IpSettings.mode === "DHCP"
                enabled: !IpSettings.blocked && IpSettings.state === IpSettings.Idle
                selected: activeFocus
                keypadActivatable: true
                onClicked: IpSettings.setMode("DHCP")

                KeyNavigation.up: ipSettingsPage.before(dhcpOption)
                KeyNavigation.down: ipSettingsPage.after(dhcpOption)
            }

            Components.MenuRow {
                id: staticOption
                //: IP settings: option, a fixed IPv4 address entered by the user
                text: qsTr("Static IPv4")
                checked: IpSettings.mode === "STATIC"
                enabled: IpSettings.staticAvailable && !IpSettings.blocked && IpSettings.state === IpSettings.Idle
                description: !IpSettings.staticAvailable
                             //: IP settings: the Static IPv4 option on a remote that cannot apply a static address
                             ? qsTr("Not available on this device")
                             : (IpSettings.savedStaticAddress !== ""
                                //: IP settings: the Static IPv4 option while DHCP is used. %1 is the stored static address
                                ? qsTr("Saved: %1 · not active").arg(IpSettings.savedStaticAddress) : "")
                selected: activeFocus
                keypadActivatable: true
                onClicked: IpSettings.setMode("STATIC")

                KeyNavigation.up: ipSettingsPage.before(staticOption)
                KeyNavigation.down: ipSettingsPage.after(staticOption)
            }

            /** STATIC FORM **/
            Column {
                id: formColumn
                Layout.fillWidth: true
                Layout.leftMargin: 20; Layout.rightMargin: 20; Layout.topMargin: 14
                visible: ipSettingsPage.formShown
                enabled: !IpSettings.blocked && IpSettings.state === IpSettings.Idle
                spacing: 20

                Text {
                    width: parent.width
                    wrapMode: Text.WordWrap
                    color: colors.textSecondary
                    //: IP settings: hint above the fields of the static form
                    text: qsTr("Static applies to IPv4 only. Use an address outside the address range of the router's DHCP server, or reserve it there.")
                    font: fonts.help()
                }

                Column {
                    width: parent.width
                    spacing: 10
                    visible: IpSettings.currentValuesAvailable

                    Components.Button {
                        id: useCurrentButton
                        width: parent.width
                        variant: "secondary"
                        //: IP settings: button that copies the address in use into the static form
                        text: qsTr("Use current values")
                        trigger: function() {
                            IpSettings.useCurrentValues();
                        }

                        KeyNavigation.up: ipSettingsPage.before(useCurrentButton)
                        KeyNavigation.down: ipSettingsPage.after(useCurrentButton)
                    }

                    Text {
                        width: parent.width
                        wrapMode: Text.WordWrap
                        color: colors.textSecondary
                        text: {
                            const values = ipSettingsPage.ipv4;
                            if (values.address === undefined) {
                                return "";
                            }
                            const dns = values.dnsServers && values.dnsServers.length > 0 ? values.dnsServers[0] : "—";
                            //: IP settings: what "Use current values" fills in. %1 address, %2 subnet mask, %3 gateway, %4 DNS server
                            return qsTr("Fills in %1, subnet mask %2, gateway %3 and DNS server %4.")
                                .arg(values.address).arg(values.netmask).arg(values.gateway ? values.gateway : "—").arg(dns);
                        }
                        font: fonts.help()
                    }
                }

                IpSettingsField {
                    id: addressField
                    field: "address"
                    value: IpSettings.address
                    //: IP settings: field of the static form
                    label: qsTr("IP address")
                    placeholderText: "192.168.1.50"
                    navUp: ipSettingsPage.before(addressField.focusItem)
                    navDown: ipSettingsPage.after(addressField.focusItem)
                    nextField: netmaskField
                }

                Components.Button {
                    id: useAnywayButton
                    width: parent.width
                    visible: IpSettings.addressInUse
                    variant: "secondary"
                    //: IP settings: under the IP address that another device uses; leads to "Apply without checking?"
                    text: qsTr("Use it anyway…")
                    trigger: function() {
                        ipSettingsPage.showDialog("forceInUse");
                    }

                    KeyNavigation.up: ipSettingsPage.before(useAnywayButton)
                    KeyNavigation.down: ipSettingsPage.after(useAnywayButton)
                }

                IpSettingsField {
                    id: netmaskField
                    field: "netmask"
                    value: IpSettings.netmask
                    //: IP settings: field of the static form
                    label: qsTr("Subnet mask")
                    placeholderText: "255.255.255.0"
                    navUp: ipSettingsPage.before(netmaskField.focusItem)
                    navDown: ipSettingsPage.after(netmaskField.focusItem)
                    nextField: gatewayField
                }

                IpSettingsField {
                    id: gatewayField
                    field: "gateway"
                    value: IpSettings.gateway
                    //: IP settings: field of the static form, the router
                    label: qsTr("Gateway")
                    placeholderText: "192.168.1.1"
                    navUp: ipSettingsPage.before(gatewayField.focusItem)
                    navDown: ipSettingsPage.after(gatewayField.focusItem)
                    nextField: dnsRepeater.count > 0 ? dnsRepeater.itemAt(0) : null
                }

                Repeater {
                    id: dnsRepeater
                    // by count: a model of the values would rebuild the fields, and lose the focus, on every change
                    model: IpSettings.formDns.length

                    IpSettingsField {
                        id: dnsField
                        field: "formDns." + index
                        value: IpSettings.formDns[index] !== undefined ? IpSettings.formDns[index] : ""
                        //: IP settings: field of a DNS server. %1 is its position in the list, 1 to 3
                        label: qsTr("DNS server %1").arg(index + 1)
                        removable: IpSettings.formDns.length > 1
                        navUp: ipSettingsPage.before(dnsField.focusItem)
                        navDown: ipSettingsPage.after(dnsField.removable ? dnsField.removeButton : dnsField.focusItem)
                        nextField: index + 1 < dnsRepeater.count ? dnsRepeater.itemAt(index + 1) : null
                        onRemoveRequested: ipSettingsPage.removeDnsServer(index)
                    }
                }

                Components.Button {
                    id: addDnsButton
                    width: parent.width
                    visible: IpSettings.formDns, IpSettings.canAdd("formDns")
                    variant: "secondary"
                    //: IP settings: adds a field for one more DNS server
                    text: qsTr("Add DNS server")
                    trigger: function() {
                        IpSettings.addEntry("formDns");
                        Qt.callLater(function() {
                            const entry = dnsRepeater.itemAt(dnsRepeater.count - 1);
                            if (entry) {
                                entry.focusItem.forceActiveFocus();
                            }
                        });
                    }

                    KeyNavigation.up: ipSettingsPage.before(addDnsButton)
                    KeyNavigation.down: ipSettingsPage.after(addDnsButton)
                }
            }

            Row {
                id: buttonRow
                Layout.fillWidth: true
                Layout.leftMargin: 20; Layout.rightMargin: 20; Layout.topMargin: 20; Layout.bottomMargin: 20
                visible: ipSettingsPage.buttonsShown
                spacing: 20

                Components.Button {
                    id: cancelButton
                    width: (buttonRow.width - buttonRow.spacing) / 2
                    variant: "secondary"
                    text: qsTr("Cancel")
                    trigger: function() {
                        IpSettings.reset(IpSettings.Main);
                    }

                    KeyNavigation.up: ipSettingsPage.before(cancelButton)
                    KeyNavigation.down: ipSettingsPage.after(cancelButton)
                    KeyNavigation.right: saveButton
                }

                Components.Button {
                    id: saveButton
                    width: (buttonRow.width - buttonRow.spacing) / 2
                    enabled: IpSettings.mainSavable
                    // a disabled control loses the focus (while saving, and when nothing is left to save): hand it on
                    onEnabledChanged: {
                        if (!enabled && !dialog.opened && ipSettingsPage.buttonNavigation.lastFocusItem === saveButton) {
                            Qt.callLater(function() {
                                const target = cancelButton.visible ? cancelButton : (IpSettings.mode === "STATIC" ? staticOption : dhcpOption);
                                if (target && target.visible) {
                                    target.forceActiveFocus();
                                }
                            });
                        }
                    }
                    //: IP settings: button that saves the settings
                    text: qsTr("Save")
                    trigger: function() {
                        ipSettingsPage.save();
                    }

                    KeyNavigation.up: ipSettingsPage.before(cancelButton)
                    KeyNavigation.down: ipSettingsPage.after(cancelButton)
                    KeyNavigation.left: cancelButton
                }
            }

            /** VALUES IN EFFECT **/
            Components.Divider {
                Layout.topMargin: 14
            }

            Text {
                Layout.fillWidth: true
                Layout.leftMargin: 20; Layout.rightMargin: 20; Layout.topMargin: 14; Layout.bottomMargin: 6
                wrapMode: Text.WordWrap
                color: colors.textPrimary
                text: ipSettingsPage.ipv4.source === "STATIC"
                      //: IP settings: heading of the IPv4 values in use, entered as a static address
                      ? qsTr("Current values · static")
                      //: IP settings: heading of the IPv4 values in use, received from the DHCP server
                      : qsTr("Current values · from DHCP")
                font: fonts.heading()
            }

            Text {
                Layout.fillWidth: true
                Layout.leftMargin: 20; Layout.rightMargin: 20; Layout.bottomMargin: 14
                visible: ipSettingsPage.ipv4.address === undefined
                wrapMode: Text.WordWrap
                color: colors.textSecondary
                //: IP settings: shown in place of the IPv4 values in use
                text: qsTr("No IPv4 address. The remote is not connected to a WiFi network.")
                font: fonts.help()
            }

            Column {
                Layout.fillWidth: true
                visible: ipSettingsPage.ipv4.address !== undefined

                Components.KeyValueRow {
                    //: IP settings: key of a value in use
                    key: qsTr("IP address")
                    value: ipSettingsPage.ipv4.address !== undefined ? ipSettingsPage.ipv4.address : ""
                    fullValue: true
                }
                Components.KeyValueRow {
                    //: IP settings: key of a value in use
                    key: qsTr("Subnet mask")
                    value: ipSettingsPage.ipv4.netmask !== undefined ? ipSettingsPage.ipv4.netmask : ""
                    fullValue: true
                }
                Components.KeyValueRow {
                    //: IP settings: key of a value in use, the router
                    key: qsTr("Gateway")
                    value: ipSettingsPage.ipv4.gateway ? ipSettingsPage.ipv4.gateway : "—"
                    fullValue: true
                }
                Components.KeyValueRow {
                    //: IP settings: key of the DNS servers in use
                    key: qsTr("DNS servers")
                    value: ipSettingsPage.ipv4.dnsServers && ipSettingsPage.ipv4.dnsServers.length > 0
                           ? ipSettingsPage.ipv4.dnsServers.join(", ") : "—"
                    stacked: true
                }
            }

            Components.MenuRow {
                id: dnsRow
                Layout.topMargin: 14
                //: IP settings: row that opens the page of the DNS servers
                text: qsTr("DNS servers")
                value: IpSettings.storedDnsServers.length === 0
                       //: IP settings, DNS servers: the servers of the DHCP server are used
                       ? qsTr("Automatic")
                       //: IP settings, DNS servers: manual servers. %1 is their number
                       : qsTr("Manual (%1)").arg(IpSettings.storedDnsServers.length)
                chevron: true
                selected: activeFocus
                keypadActivatable: true
                onClicked: ipSettingsPage.openSubPage(dnsRow, "qrc:/settings/settings/IpSettingsDns.qml")

                KeyNavigation.up: ipSettingsPage.before(dnsRow)
                KeyNavigation.down: ipSettingsPage.after(dnsRow)
            }

            Components.MenuRow {
                id: advancedRow
                Layout.bottomMargin: 20
                //: IP settings: row that opens the page of the time servers, the search domain and IPv6
                text: qsTr("Advanced")
                chevron: true
                selected: activeFocus
                keypadActivatable: true
                onClicked: ipSettingsPage.openSubPage(advancedRow, "qrc:/settings/settings/IpSettingsAdvanced.qml")

                KeyNavigation.up: ipSettingsPage.before(advancedRow)
                KeyNavigation.down: ipSettingsPage.after(advancedRow)
            }
        }
    }

    IpSettingsDialog {
        id: dialog

        // the control the page comes back to can be gone or disabled after the outcome (Save with nothing left to save)
        onClosed: Qt.callLater(function() {
            const item = ipSettingsPage.buttonNavigation.lastFocusItem;
            if (dialog.visible || (item && item.visible && item.enabled)) {
                return;
            }
            const target = cancelButton.visible ? cancelButton
                                                : (IpSettings.mode === "STATIC" ? staticOption : dhcpOption);
            target.forceActiveFocus();
        })

        onPrimary: {
            switch (ipSettingsPage.dialogMode) {
            case "reconnect":
                IpSettings.save(IpSettings.Main);
                break;
            case "failed":
                IpSettings.edit();
                Qt.callLater(function() { addressField.focusItem.forceActiveFocus(); });
                break;
            case "force":
            case "forceInUse":
                IpSettings.applyAnyway();
                break;
            }
        }

        onSecondary: {
            switch (ipSettingsPage.dialogMode) {
            case "failed":
                ipSettingsPage.showDialog("force");
                break;
            case "force":
                // Cancelled: the "Not applied" warning again
                ipSettingsPage.showDialog("failed");
                break;
            }
        }

        onDismissed: {
            switch (ipSettingsPage.dialogMode) {
            case "failed":
            case "applied":
                IpSettings.acknowledgeOutcome();
                break;
            case "force":
                ipSettingsPage.showDialog("failed");
                break;
            }
        }
    }

    // The DNS servers or the advanced settings over this page; they take the input when they are loaded and give it
    // back when they go. The row that opened the page takes the focus back.
    Loader {
        id: subPageLoader
        anchors.fill: parent
        z: 500

        onLoaded: subPageLoader.item.buttonNavigation.takeControl()

        Connections {
            target: subPageLoader.item
            ignoreUnknownSignals: true

            function onDone() {
                const row = ipSettingsPage.subPageRow;
                subPageLoader.source = "";
                if (row) {
                    row.forceActiveFocus();
                }
            }
        }
    }
}

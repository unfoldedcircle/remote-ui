// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>

// The rules of the IP settings form (openspec network-ip-settings, "IPv4 values follow the address rules" and
// "Advanced page"): plain functions without Qt Quick, so they are unit tested alone (ADR 0009, ADR 0012). The core
// checks the same rules again; these give the user the error at the field before anything is sent.
namespace uc {
namespace ipv4 {

// What is wrong with a value. The form turns it into the message of the field.
enum class Error {
    None,
    Empty,               // a required value is missing
    Format,              // not four numbers from 0 to 255 separated by dots
    Netmask,             // not a contiguous mask from 255.0.0.0 to 255.255.255.252
    Reserved,            // 0.x, 127.x, 169.254.x or 224.x and above: not the address of a device
    NetworkAddress,      // the network address of its subnet
    BroadcastAddress,    // the broadcast address of its subnet
    OutsideSubnet,       // the gateway is not in the subnet of the address
    SameAsAddress,       // the gateway is the address itself
    HostNameCharacters,  // a character other than a letter, a digit, "-" or "."
    HostNameLabel,       // an empty part between dots, or one that starts or ends with "-"
    HostNameLength,      // longer than 253 characters
};

// Four decimal numbers from 0 to 255 separated by dots, without leading zeros or blanks. False leaves *address alone.
bool    parse(const QString& text, quint32* address);
QString toString(quint32 address);

// The prefix length of a contiguous mask (255.255.255.0: 24), -1 for a mask that is not contiguous.
int prefixLength(quint32 mask);

// The first and the last address a device can use in the subnet of address and mask.
quint32 firstHost(quint32 address, quint32 mask);
quint32 lastHost(quint32 address, quint32 mask);

// Text that consists of digits and dots only is meant as an address, everything else as a host name.
bool looksLikeAddress(const QString& text);

// A single field. An empty optional value is None; an empty required one is Empty.
Error checkAddress(const QString& address, const QString& netmask);
Error checkNetmask(const QString& netmask);
Error checkGateway(const QString& gateway, const QString& address, const QString& netmask);
Error checkServerAddress(const QString& server);
Error checkHostName(const QString& name);
// a time server: an IPv4 address or a host name
Error checkTimeServer(const QString& server);

}  // namespace ipv4
}  // namespace uc

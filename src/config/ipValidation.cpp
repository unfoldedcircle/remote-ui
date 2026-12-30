// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ipValidation.h"

#include <QStringList>

namespace uc {
namespace ipv4 {

bool parse(const QString& text, quint32* address) {
    const QStringList parts = text.split(QLatin1Char('.'));
    if (parts.size() != 4) {
        return false;
    }

    quint32 result = 0;
    for (const QString& part : parts) {
        if (part.isEmpty() || part.size() > 3 || (part.size() > 1 && part.at(0) == QLatin1Char('0'))) {
            return false;
        }
        for (const QChar c : part) {
            if (c < QLatin1Char('0') || c > QLatin1Char('9')) {
                return false;
            }
        }
        const uint value = part.toUInt();
        if (value > 255) {
            return false;
        }
        result = (result << 8) | value;
    }

    *address = result;
    return true;
}

QString toString(quint32 address) {
    return QStringLiteral("%1.%2.%3.%4")
        .arg((address >> 24) & 0xFF)
        .arg((address >> 16) & 0xFF)
        .arg((address >> 8) & 0xFF)
        .arg(address & 0xFF);
}

int prefixLength(quint32 mask) {
    const quint32 inverted = ~mask;
    // contiguous: the host part is a run of ones from bit 0
    if ((inverted & (inverted + 1)) != 0) {
        return -1;
    }
    int length = 0;
    while (length < 32 && (mask & (0x80000000u >> length)) != 0) {
        length++;
    }
    return length;
}

quint32 firstHost(quint32 address, quint32 mask) {
    return (address & mask) + 1;
}

quint32 lastHost(quint32 address, quint32 mask) {
    return (address | ~mask) - 1;
}

bool looksLikeAddress(const QString& text) {
    if (text.isEmpty()) {
        return false;
    }
    for (const QChar c : text) {
        if (c != QLatin1Char('.') && (c < QLatin1Char('0') || c > QLatin1Char('9'))) {
            return false;
        }
    }
    return true;
}

static bool isReserved(quint32 address) {
    const quint32 first = address >> 24;
    return first == 0 || first == 127 || first >= 224 || (address >> 16) == ((169u << 8) | 254u);
}

static bool validMask(const QString& netmask, quint32* mask) {
    if (!parse(netmask, mask)) {
        return false;
    }
    const int length = prefixLength(*mask);
    return length >= 8 && length <= 30;
}

Error checkAddress(const QString& address, const QString& netmask) {
    if (address.isEmpty()) {
        return Error::Empty;
    }
    quint32 value = 0;
    if (!parse(address, &value)) {
        return Error::Format;
    }
    if (isReserved(value)) {
        return Error::Reserved;
    }

    // the subnet is only known with a valid mask; the mask field has its own error otherwise
    quint32 mask = 0;
    if (!validMask(netmask, &mask)) {
        return Error::None;
    }
    if ((value & ~mask) == 0) {
        return Error::NetworkAddress;
    }
    if ((value & ~mask) == ~mask) {
        return Error::BroadcastAddress;
    }
    return Error::None;
}

Error checkNetmask(const QString& netmask) {
    if (netmask.isEmpty()) {
        return Error::Empty;
    }
    quint32 mask = 0;
    if (!parse(netmask, &mask)) {
        return Error::Format;
    }
    return validMask(netmask, &mask) ? Error::None : Error::Netmask;
}

Error checkGateway(const QString& gateway, const QString& address, const QString& netmask) {
    if (gateway.isEmpty()) {
        return Error::Empty;
    }
    quint32 value = 0;
    if (!parse(gateway, &value)) {
        return Error::Format;
    }

    // the subnet is only known with a valid address and mask, which have their own errors otherwise
    quint32 own = 0;
    quint32 mask = 0;
    if (checkAddress(address, netmask) != Error::None || !parse(address, &own) || !validMask(netmask, &mask)) {
        return Error::None;
    }
    if ((value & mask) != (own & mask)) {
        return Error::OutsideSubnet;
    }
    if (value == own) {
        return Error::SameAsAddress;
    }
    if ((value & ~mask) == 0) {
        return Error::NetworkAddress;
    }
    if ((value & ~mask) == ~mask) {
        return Error::BroadcastAddress;
    }
    return Error::None;
}

Error checkServerAddress(const QString& server) {
    if (server.isEmpty()) {
        return Error::Empty;
    }
    quint32 value = 0;
    return parse(server, &value) ? Error::None : Error::Format;
}

Error checkHostName(const QString& name) {
    if (name.isEmpty()) {
        return Error::Empty;
    }
    for (const QChar c : name) {
        const bool allowed =
            (c >= QLatin1Char('a') && c <= QLatin1Char('z')) || (c >= QLatin1Char('A') && c <= QLatin1Char('Z')) ||
            (c >= QLatin1Char('0') && c <= QLatin1Char('9')) || c == QLatin1Char('-') || c == QLatin1Char('.');
        if (!allowed) {
            return Error::HostNameCharacters;
        }
    }
    for (const QString& label : name.split(QLatin1Char('.'))) {
        if (label.isEmpty() || label.startsWith(QLatin1Char('-')) || label.endsWith(QLatin1Char('-'))) {
            return Error::HostNameLabel;
        }
    }
    if (name.size() > 253) {
        return Error::HostNameLength;
    }
    return Error::None;
}

Error checkTimeServer(const QString& server) {
    if (looksLikeAddress(server)) {
        return checkServerAddress(server);
    }
    return checkHostName(server);
}

}  // namespace ipv4
}  // namespace uc

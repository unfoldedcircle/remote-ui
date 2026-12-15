// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QtTest>

#include "config/ipValidation.h"

using uc::ipv4::Error;

Q_DECLARE_METATYPE(uc::ipv4::Error)

/**
 * The rules of the IP settings form (openspec network-ip-settings, "IPv4 values follow the address rules" and
 * "Advanced page").
 */
class testIpValidation : public QObject {
    Q_OBJECT

 private slots:
    void parse_data();
    void parse();
    void prefixLength_data();
    void prefixLength();
    void usableRange();

    void checkAddress_data();
    void checkAddress();
    void checkNetmask_data();
    void checkNetmask();
    void checkGateway_data();
    void checkGateway();
    void checkServerAddress_data();
    void checkServerAddress();
    void checkHostName_data();
    void checkHostName();
    void checkTimeServer_data();
    void checkTimeServer();
};

void testIpValidation::parse_data() {
    QTest::addColumn<QString>("text");
    QTest::addColumn<bool>("valid");
    QTest::addColumn<quint32>("address");

    QTest::newRow("private") << "192.168.2.34" << true << quint32(0xC0A80222);
    QTest::newRow("zeros") << "0.0.0.0" << true << quint32(0);
    QTest::newRow("all 255") << "255.255.255.255" << true << quint32(0xFFFFFFFF);
    QTest::newRow("octet above 255") << "192.168.2.256" << false << quint32(0);
    QTest::newRow("three numbers") << "192.168.2" << false << quint32(0);
    QTest::newRow("five numbers") << "192.168.2.1.1" << false << quint32(0);
    QTest::newRow("empty part") << "192.168..1" << false << quint32(0);
    QTest::newRow("trailing dot") << "192.168.2.1." << false << quint32(0);
    QTest::newRow("leading zero") << "192.168.02.1" << false << quint32(0);
    QTest::newRow("sign") << "192.168.+2.1" << false << quint32(0);
    QTest::newRow("blank") << "192.168. 2.1" << false << quint32(0);
    QTest::newRow("letters") << "a.b.c.d" << false << quint32(0);
    QTest::newRow("empty") << "" << false << quint32(0);
}

void testIpValidation::parse() {
    QFETCH(QString, text);
    QFETCH(bool, valid);
    QFETCH(quint32, address);

    quint32 result = 0;
    QCOMPARE(uc::ipv4::parse(text, &result), valid);
    if (valid) {
        QCOMPARE(result, address);
        QCOMPARE(uc::ipv4::toString(result), text);
    }
}

void testIpValidation::prefixLength_data() {
    QTest::addColumn<QString>("mask");
    QTest::addColumn<int>("length");

    QTest::newRow("/8") << "255.0.0.0" << 8;
    QTest::newRow("/16") << "255.255.0.0" << 16;
    QTest::newRow("/24") << "255.255.255.0" << 24;
    QTest::newRow("/30") << "255.255.255.252" << 30;
    QTest::newRow("/31") << "255.255.255.254" << 31;
    QTest::newRow("/32") << "255.255.255.255" << 32;
    QTest::newRow("/0") << "0.0.0.0" << 0;
    QTest::newRow("not contiguous") << "255.0.255.0" << -1;
    QTest::newRow("hole at the end") << "255.255.255.253" << -1;
}

void testIpValidation::prefixLength() {
    QFETCH(QString, mask);
    QFETCH(int, length);

    quint32 value = 0;
    QVERIFY(uc::ipv4::parse(mask, &value));
    QCOMPARE(uc::ipv4::prefixLength(value), length);
}

void testIpValidation::usableRange() {
    quint32 address = 0;
    quint32 mask = 0;

    QVERIFY(uc::ipv4::parse("192.168.2.34", &address));
    QVERIFY(uc::ipv4::parse("255.255.255.0", &mask));
    QCOMPARE(uc::ipv4::toString(uc::ipv4::firstHost(address, mask)), QStringLiteral("192.168.2.1"));
    QCOMPARE(uc::ipv4::toString(uc::ipv4::lastHost(address, mask)), QStringLiteral("192.168.2.254"));

    QVERIFY(uc::ipv4::parse("10.20.30.40", &address));
    QVERIFY(uc::ipv4::parse("255.0.0.0", &mask));
    QCOMPARE(uc::ipv4::toString(uc::ipv4::firstHost(address, mask)), QStringLiteral("10.0.0.1"));
    QCOMPARE(uc::ipv4::toString(uc::ipv4::lastHost(address, mask)), QStringLiteral("10.255.255.254"));

    QVERIFY(uc::ipv4::parse("192.168.2.5", &address));
    QVERIFY(uc::ipv4::parse("255.255.255.252", &mask));
    QCOMPARE(uc::ipv4::toString(uc::ipv4::firstHost(address, mask)), QStringLiteral("192.168.2.5"));
    QCOMPARE(uc::ipv4::toString(uc::ipv4::lastHost(address, mask)), QStringLiteral("192.168.2.6"));
}

void testIpValidation::checkAddress_data() {
    QTest::addColumn<QString>("address");
    QTest::addColumn<QString>("netmask");
    QTest::addColumn<Error>("error");

    QTest::newRow("valid /24") << "192.168.2.34" << "255.255.255.0" << Error::None;
    QTest::newRow("valid /8") << "10.1.2.3" << "255.0.0.0" << Error::None;
    QTest::newRow("valid /30") << "192.168.2.6" << "255.255.255.252" << Error::None;
    QTest::newRow("empty") << "" << "255.255.255.0" << Error::Empty;
    QTest::newRow("format") << "192.168.2" << "255.255.255.0" << Error::Format;
    QTest::newRow("network address") << "192.168.2.0" << "255.255.255.0" << Error::NetworkAddress;
    QTest::newRow("broadcast address") << "192.168.2.255" << "255.255.255.0" << Error::BroadcastAddress;
    QTest::newRow("network address /30") << "192.168.2.4" << "255.255.255.252" << Error::NetworkAddress;
    QTest::newRow("broadcast address /30") << "192.168.2.7" << "255.255.255.252" << Error::BroadcastAddress;
    QTest::newRow("network address /8") << "10.0.0.0" << "255.0.0.0" << Error::NetworkAddress;
    QTest::newRow("0.x") << "0.1.2.3" << "255.0.0.0" << Error::Reserved;
    QTest::newRow("127.x") << "127.0.0.1" << "255.0.0.0" << Error::Reserved;
    QTest::newRow("169.254.x") << "169.254.10.1" << "255.255.0.0" << Error::Reserved;
    QTest::newRow("169.253.x is fine") << "169.253.10.1" << "255.255.0.0" << Error::None;
    QTest::newRow("224.x") << "224.0.0.1" << "255.255.255.0" << Error::Reserved;
    QTest::newRow("240.x") << "240.1.1.1" << "255.255.255.0" << Error::Reserved;
    QTest::newRow("223.x is fine") << "223.1.1.1" << "255.255.255.0" << Error::None;
    // without a valid mask the subnet is not known: only the mask field has an error
    QTest::newRow("no mask yet") << "192.168.2.0" << "" << Error::None;
    QTest::newRow("invalid mask") << "192.168.2.0" << "255.0.255.0" << Error::None;
}

void testIpValidation::checkAddress() {
    QFETCH(QString, address);
    QFETCH(QString, netmask);
    QFETCH(Error, error);

    QCOMPARE(uc::ipv4::checkAddress(address, netmask), error);
}

void testIpValidation::checkNetmask_data() {
    QTest::addColumn<QString>("netmask");
    QTest::addColumn<Error>("error");

    QTest::newRow("/8") << "255.0.0.0" << Error::None;
    QTest::newRow("/24") << "255.255.255.0" << Error::None;
    QTest::newRow("/30") << "255.255.255.252" << Error::None;
    QTest::newRow("/31") << "255.255.255.254" << Error::Netmask;
    QTest::newRow("/32") << "255.255.255.255" << Error::Netmask;
    QTest::newRow("/7") << "254.0.0.0" << Error::Netmask;
    QTest::newRow("not contiguous") << "255.255.0.255" << Error::Netmask;
    QTest::newRow("format") << "255.255.255" << Error::Format;
    QTest::newRow("empty") << "" << Error::Empty;
}

void testIpValidation::checkNetmask() {
    QFETCH(QString, netmask);
    QFETCH(Error, error);

    QCOMPARE(uc::ipv4::checkNetmask(netmask), error);
}

void testIpValidation::checkGateway_data() {
    QTest::addColumn<QString>("gateway");
    QTest::addColumn<QString>("address");
    QTest::addColumn<QString>("netmask");
    QTest::addColumn<Error>("error");

    QTest::newRow("valid") << "192.168.2.1" << "192.168.2.34" << "255.255.255.0" << Error::None;
    QTest::newRow("outside the subnet") << "192.168.3.1" << "192.168.2.34" << "255.255.255.0" << Error::OutsideSubnet;
    QTest::newRow("inside a /16") << "192.168.3.1" << "192.168.2.34" << "255.255.0.0" << Error::None;
    QTest::newRow("the address") << "192.168.2.34" << "192.168.2.34" << "255.255.255.0" << Error::SameAsAddress;
    QTest::newRow("network address") << "192.168.2.0" << "192.168.2.34" << "255.255.255.0" << Error::NetworkAddress;
    QTest::newRow("broadcast address") << "192.168.2.255" << "192.168.2.34" << "255.255.255.0"
                                       << Error::BroadcastAddress;
    QTest::newRow("empty") << "" << "192.168.2.34" << "255.255.255.0" << Error::Empty;
    QTest::newRow("format") << "192.168.2.1.5" << "192.168.2.34" << "255.255.255.0" << Error::Format;
    // without a valid address and mask the subnet is not known: their fields have the error
    QTest::newRow("invalid address") << "192.168.3.1" << "192.168.2.0" << "255.255.255.0" << Error::None;
    QTest::newRow("no mask") << "192.168.3.1" << "192.168.2.34" << "" << Error::None;
}

void testIpValidation::checkGateway() {
    QFETCH(QString, gateway);
    QFETCH(QString, address);
    QFETCH(QString, netmask);
    QFETCH(Error, error);

    QCOMPARE(uc::ipv4::checkGateway(gateway, address, netmask), error);
}

void testIpValidation::checkServerAddress_data() {
    QTest::addColumn<QString>("server");
    QTest::addColumn<Error>("error");

    QTest::newRow("valid") << "9.9.9.9" << Error::None;
    QTest::newRow("format") << "9.9.9" << Error::Format;
    QTest::newRow("host name") << "dns.example.lan" << Error::Format;
    QTest::newRow("empty") << "" << Error::Empty;
}

void testIpValidation::checkServerAddress() {
    QFETCH(QString, server);
    QFETCH(Error, error);

    QCOMPARE(uc::ipv4::checkServerAddress(server), error);
}

void testIpValidation::checkHostName_data() {
    QTest::addColumn<QString>("name");
    QTest::addColumn<Error>("error");

    QTest::newRow("simple") << "lan" << Error::None;
    QTest::newRow("dotted") << "ntp.example.lan" << Error::None;
    QTest::newRow("hyphen inside") << "time-server.home-net" << Error::None;
    QTest::newRow("digits") << "0.pool.ntp.org" << Error::None;
    QTest::newRow("underscore") << "ntp.example_lan" << Error::HostNameCharacters;
    QTest::newRow("blank") << "ntp example" << Error::HostNameCharacters;
    QTest::newRow("umlaut") << "zeitgeber.ä" << Error::HostNameCharacters;
    QTest::newRow("leading hyphen") << "-ntp.lan" << Error::HostNameLabel;
    QTest::newRow("trailing hyphen") << "ntp-.lan" << Error::HostNameLabel;
    QTest::newRow("hyphen at the end of the name") << "ntp.lan-" << Error::HostNameLabel;
    QTest::newRow("empty label") << "ntp..lan" << Error::HostNameLabel;
    QTest::newRow("leading dot") << ".lan" << Error::HostNameLabel;
    QTest::newRow("253 characters") << QString(63, 'a') + "." + QString(63, 'b') + "." + QString(63, 'c') + "." +
                                           QString(61, 'd')
                                    << Error::None;
    QTest::newRow("254 characters") << QString(63, 'a') + "." + QString(63, 'b') + "." + QString(63, 'c') + "." +
                                           QString(62, 'd')
                                    << Error::HostNameLength;
    QTest::newRow("empty") << "" << Error::Empty;
}

void testIpValidation::checkHostName() {
    QFETCH(QString, name);
    QFETCH(Error, error);

    QCOMPARE(uc::ipv4::checkHostName(name), error);
}

void testIpValidation::checkTimeServer_data() {
    QTest::addColumn<QString>("server");
    QTest::addColumn<Error>("error");

    QTest::newRow("address") << "192.168.2.1" << Error::None;
    QTest::newRow("host name") << "ntp.example.lan" << Error::None;
    QTest::newRow("digits and dots are an address") << "192.168.2" << Error::Format;
    QTest::newRow("invalid host name") << "ntp.example_lan" << Error::HostNameCharacters;
}

void testIpValidation::checkTimeServer() {
    QFETCH(QString, server);
    QFETCH(Error, error);

    QCOMPARE(uc::ipv4::checkTimeServer(server), error);
}

QTEST_GUILESS_MAIN(testIpValidation)
#include "test_ip_validation.moc"

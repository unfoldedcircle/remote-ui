// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QTemporaryFile>
#include <QtTest>

#include "core/core.h"
#include "system/wifi.h"
#include "test/common/fakeCore.h"
#include "ui/notification.h"

// an unreachable address: the socket connection attempt is asynchronous and never completes during a test
static const QString kTestUrl = QStringLiteral("ws://127.0.0.1:1/ws");

using uc::hw::Security;
using uc::hw::Wifi;

/**
 * The security type of the current connection is derived from the key management string wpa_supplicant reports
 * through the core. A Remote 3 on a WPA3 network reports "SAE", which used to convert to -1.
 */
class testWifi : public QObject {
    Q_OBJECT

 private slots:
    void securityFromKeyManagement_data();
    void securityFromKeyManagement();

    void clearNetworkList_announcesTheChangeBeforeTheObjectsGo();
    void emptyScanResult_updatesTheScanState();

    void ipv4_followsTheStatusAndNetworkChange();

 private:
    static uc::core::AccessPointScan accessPoint(const QString& ssid, int signal);
};

uc::core::AccessPointScan testWifi::accessPoint(const QString& ssid, int signal) {
    uc::core::AccessPointScan ap;
    ap.ssid = ssid;
    ap.ssidHex = QString::fromLatin1(ssid.toUtf8().toHex());
    ap.signalLevel = signal;
    ap.auth = QStringLiteral("WPA2-PSK");
    return ap;
}

void testWifi::securityFromKeyManagement_data() {
    QTest::addColumn<QString>("keyManagement");
    QTest::addColumn<Security::Enum>("expected");

    QTest::newRow("empty") << "" << Security::OPEN;
    QTest::newRow("none") << "NONE" << Security::OPEN;
    QTest::newRow("wpa psk") << "WPA-PSK" << Security::WPA_PSK;
    QTest::newRow("wpa2 psk") << "WPA2-PSK" << Security::WPA2_PSK;
    QTest::newRow("wpa2 psk sha256") << "WPA2-PSK-SHA256" << Security::WPA2_PSK;
    QTest::newRow("wpa psk sha256 (wpa_supplicant spelling)") << "WPA-PSK-SHA256" << Security::WPA_PSK;
    QTest::newRow("wpa3 sae, as a Remote 3 reports it") << "SAE" << Security::WPA3_SAE;
    QTest::newRow("fast transition sae") << "FT-SAE" << Security::WPA3_SAE;
    QTest::newRow("wpa eap") << "WPA-EAP" << Security::WPA_EAP;
    QTest::newRow("wpa2 eap") << "WPA2-EAP" << Security::WPA2_EAP;
    QTest::newRow("lower case") << "wpa2-psk" << Security::WPA2_PSK;
    // never -1: unknown means encrypted
    QTest::newRow("unknown") << "OWE" << Security::WPA2_PSK;
}

void testWifi::securityFromKeyManagement() {
    QFETCH(QString, keyManagement);
    QFETCH(Security::Enum, expected);

    QCOMPARE(Wifi::securityFromKeyManagement(keyManagement), expected);
}

/**
 * The WiFi settings clear the list of available networks when a dialog opens on top of them. The objects were
 * deleted without the list being announced as changed: the rows of the settings page kept pointing at deleted
 * objects until the next scan result rebuilt them.
 */
void testWifi::clearNetworkList_announcesTheChangeBeforeTheObjectsGo() {
    uc::core::Api        api(kTestUrl);
    uc::ui::Notification notification;
    Wifi                 wifi(&api);

    wifi.updateNetworkList(false, {accessPoint("Home", -50), accessPoint("Office", -70)});
    QCOMPARE(wifi.getNetworkList().size(), 2);
    QPointer<uc::hw::WifiNetwork> row = wifi.getNetworkList().first();

    QSignalSpy listChanged(&wifi, &Wifi::networkListChanged);
    bool       rowAliveWhenAnnounced = false;
    QObject::connect(&wifi, &Wifi::networkListChanged, &wifi, [&] { rowAliveWhenAnnounced = !row.isNull(); });

    wifi.clearNetworkList();

    QCOMPARE(listChanged.count(), 1);
    QVERIFY(wifi.getNetworkList().isEmpty());
    // the views let go of the row while it still exists, it is deleted afterwards
    QVERIFY(rowAliveWhenAnnounced);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(row.isNull());

    // nothing to clear: nothing announced
    wifi.clearNetworkList();
    QCOMPARE(listChanged.count(), 1);
}

void testWifi::emptyScanResult_updatesTheScanState() {
    uc::core::Api        api(kTestUrl);
    uc::ui::Notification notification;
    Wifi                 wifi(&api);

    wifi.updateNetworkList(true, {accessPoint("Home", -50)});
    QVERIFY(wifi.getScanActive());
    QCOMPARE(wifi.getNetworkList().size(), 1);

    // the scan ended without access points: the scan state follows, the list is kept
    wifi.updateNetworkList(false, {});
    QVERIFY(!wifi.getScanActive());
    QCOMPARE(wifi.getNetworkList().size(), 1);
}

/**
 * The IPv4 configuration in effect comes from the WiFi status and from the network_change event: a status or an
 * ONLINE event without ipv4, and every other state, clear it (openspec wifi, "IPv4 configuration in effect").
 */
void testWifi::ipv4_followsTheStatusAndNetworkChange() {
    QTemporaryFile token;
    QVERIFY(token.open());
    token.write("test-token");
    token.flush();
    qputenv("UC_TOKEN_PATH", QFile::encodeName(token.fileName()));

    FakeCore core;
    // the status request at the connection gets a DHCP lease
    core.onRequest = [&core](const QVariantMap& request) {
        if (request.value("msg").toString() == QLatin1String("get_wifi_status")) {
            core.answer(request.value("id").toInt(), 200, "wifi_status", R"({"wpa_state": "COMPLETED",
                "ip_address": "192.168.2.57", "ipv4": {"source": "DHCP", "address": "192.168.2.57",
                "netmask": "255.255.255.0", "gateway": "192.168.2.1", "dns_servers": ["192.168.2.1"]}})");
        }
    };
    uc::core::Api api(core.url());
    Wifi          wifi(&api);
    QSignalSpy    changed(&wifi, &Wifi::ipv4Changed);

    QTRY_COMPARE(wifi.getIpv4().value("address").toString(), QStringLiteral("192.168.2.57"));
    QCOMPARE(wifi.getIpv4().value("source").toString(), QStringLiteral("DHCP"));
    QCOMPARE(wifi.getIpv4().value("netmask").toString(), QStringLiteral("255.255.255.0"));
    QCOMPARE(wifi.getIpv4().value("gateway").toString(), QStringLiteral("192.168.2.1"));
    QCOMPARE(wifi.getIpv4().value("dnsServers").toStringList(), QStringList({"192.168.2.1"}));
    QVERIFY(wifi.getIpv4Status().valid);
    QCOMPARE(changed.count(), 1);

    // a new lease after a change
    core.send(R"({"kind": "event", "msg": "network_change", "msg_data": {"state": "ONLINE",
        "ipv4": {"source": "STATIC", "address": "192.168.2.34", "netmask": "255.255.255.0"}}})");
    QTRY_COMPARE(wifi.getIpv4().value("address").toString(), QStringLiteral("192.168.2.34"));
    QCOMPARE(wifi.getIpv4().value("source").toString(), QStringLiteral("STATIC"));
    QCOMPARE(changed.count(), 2);

    // offline: no configuration in effect
    core.send(R"({"kind": "event", "msg": "network_change", "msg_data": {"state": "OFFLINE"}})");
    QTRY_VERIFY(wifi.getIpv4().isEmpty());
    QVERIFY(!wifi.getIpv4Status().valid);

    // a status without ipv4 clears it as well
    core.send(R"({"kind": "event", "msg": "network_change", "msg_data": {"state": "ONLINE",
        "ipv4": {"source": "DHCP", "address": "192.168.2.57", "netmask": "255.255.255.0"}}})");
    QTRY_VERIFY(!wifi.getIpv4().isEmpty());
    core.onRequest = [&core](const QVariantMap& request) {
        core.answer(request.value("id").toInt(), 200, "wifi_status", R"({"wpa_state": "DISCONNECTED"})");
    };
    wifi.getWifiStatus();
    QTRY_VERIFY(wifi.getIpv4().isEmpty());
}

QTEST_GUILESS_MAIN(testWifi)

#include "test_wifi.moc"

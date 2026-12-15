// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QJsonDocument>
#include <QPointer>
#include <QTemporaryFile>
#include <QWebSocket>
#include <QWebSocketServer>
#include <QtTest>

#include "core/core.h"

using uc::core::Api;
using uc::core::cfgNetwork;

/**
 * A core on a local WebSocket: asks the UI to authenticate, accepts it and records every request. The test sends the
 * responses and events itself, so the parsing is tested from the message the core sends to the signal the UI gets.
 */
class FakeCore {
 public:
    FakeCore() {
        QObject::connect(&m_server, &QWebSocketServer::newConnection, [this] {
            QWebSocket* socket = m_server.nextPendingConnection();
            m_socket = socket;
            QObject::connect(socket, &QWebSocket::textMessageReceived, [this, socket](const QString& message) {
                const QVariantMap request = QJsonDocument::fromJson(message.toUtf8()).toVariant().toMap();
                if (request.value("msg").toString() == QLatin1String("auth")) {
                    socket->sendTextMessage(
                        QStringLiteral(R"({"kind": "resp", "req_id": %1, "code": 200, "msg": "authentication"})")
                            .arg(request.value("id").toInt()));
                    return;
                }
                requests.append(request);
            });
            socket->sendTextMessage(QStringLiteral(R"({"kind": "event", "msg": "auth_required", "msg_data": {}})"));
        });
        m_server.listen(QHostAddress::LocalHost);
    }

    QString url() const { return QStringLiteral("ws://127.0.0.1:%1/ws").arg(m_server.serverPort()); }

    void send(const QString& json) {
        if (m_socket) {
            m_socket->sendTextMessage(json);
        }
    }

    // every request except the authentication, in order
    QList<QVariantMap> requests;

 private:
    QWebSocketServer     m_server{QStringLiteral("core"), QWebSocketServer::NonSecureMode};
    QPointer<QWebSocket> m_socket;
};

/**
 * The network configuration of the `get_config` response and of the `configuration_change` event: what the core
 * sends today reaches the UI with the same values on both paths. Then the IP settings: their fields in every network
 * configuration, the request that changes them and its answer, and the IPv4 configuration in effect of the WiFi
 * status and the network_change event.
 */
class testNetworkCfg : public QObject {
    Q_OBJECT

 private slots:
    void initTestCase();

    void getConfig_networkFields();
    void configurationChange_networkFields();
    void configurationChange_withoutBand_hasNoBands();

    void parse_ipFields();
    void parse_missingIpFields();
    void parse_unknownValues();
    void configurationChange_ipFields();

    void setNetworkIpCfg_sendsWifiOnly();
    void setNetworkIpCfg_answer200();
    void setNetworkIpCfg_answer202();
    void setNetworkIpCfg_answer400WithErrors();
    void setNetworkIpCfg_answer409();
    void setNetworkIpCfg_timeOut();
    void setNetworkIpCfg_notSent();
    void getNetworkCfg_answer();

    void wifiStatus_ipv4();
    void wifiStatus_withoutIpv4();
    void networkChange_online();
    void networkChange_onlineWithoutIpv4();
    void networkChange_offline();

 private:
    QTemporaryFile m_token;
};

// the get_config answer of a Remote 3 with the network fields of a released core
static const char* kConfigResponse = R"({"kind": "resp", "req_id": 900, "code": 200, "msg": "configuration",
    "msg_data": {"network": {"bt_enabled": true, "wifi_enabled": true, "bt": {"address": "AA:BB:CC:DD:EE:FF"},
        "wifi": {"wake_on_wlan": {"enabled": true}, "bands": ["auto", "a", "b"], "band": "a",
                 "ipv4_type": "DHCP", "scan_interval_sec": 25}}}})";

static const char* kConfigChangeEvent = R"({"kind": "event", "msg": "configuration_change", "cat": "REMOTE",
    "msg_data": {"new_state": {"network": {"bt_enabled": false, "wifi_enabled": true,
        "bt": {"address": "AA:BB:CC:DD:EE:FF"},
        "wifi": {"wake_on_wlan": {"enabled": false}, "bands": ["auto", "b"], "band": "b", "ipv4_type": "DHCP",
                 "scan_interval_sec": 10}}}}})";

void testNetworkCfg::initTestCase() {
    QVERIFY(m_token.open());
    m_token.write("test-token");
    m_token.flush();
    qputenv("UC_TOKEN_PATH", QFile::encodeName(m_token.fileName()));
}

void testNetworkCfg::getConfig_networkFields() {
    FakeCore   core;
    Api        api(core.url());
    QSignalSpy connected(&api, &Api::connected);
    QVERIFY(connected.wait());

    cfgNetwork received;
    int        count = 0;
    QObject::connect(&api, &Api::configChanged, &api, [&](int, int, uc::core::Config config) {
        received = config.networkCfg;
        count++;
    });

    core.send(QString::fromUtf8(kConfigResponse));
    QTRY_COMPARE(count, 1);

    QCOMPARE(received.bluetoothEnabled, true);
    QCOMPARE(received.wifiEnabled, true);
    QCOMPARE(received.bluetoothMac, QStringLiteral("AA:BB:CC:DD:EE:FF"));
    QCOMPARE(received.wifi.wowlan, true);
    QCOMPARE(received.wifi.bands, QStringList({"auto", "a", "b"}));
    QCOMPARE(received.wifi.band, QStringLiteral("a"));
    QCOMPARE(received.wifi.ipv4Type, QStringLiteral("DHCP"));
    QCOMPARE(received.wifi.scanIntervalSec, 25);
}

void testNetworkCfg::configurationChange_networkFields() {
    FakeCore   core;
    Api        api(core.url());
    QSignalSpy connected(&api, &Api::connected);
    QVERIFY(connected.wait());

    cfgNetwork received;
    int        count = 0;
    QObject::connect(&api, &Api::cfgNetworkChanged, &api, [&](cfgNetwork config) {
        received = config;
        count++;
    });

    core.send(QString::fromUtf8(kConfigChangeEvent));
    QTRY_COMPARE(count, 1);

    QCOMPARE(received.bluetoothEnabled, false);
    QCOMPARE(received.wifiEnabled, true);
    QCOMPARE(received.bluetoothMac, QStringLiteral("AA:BB:CC:DD:EE:FF"));
    QCOMPARE(received.wifi.wowlan, false);
    QCOMPARE(received.wifi.bands, QStringList({"auto", "b"}));
    QCOMPARE(received.wifi.band, QStringLiteral("b"));
    QCOMPARE(received.wifi.ipv4Type, QStringLiteral("DHCP"));
    QCOMPARE(received.wifi.scanIntervalSec, 10);
}

// the band list is read together with the band: a configuration without a band has no band list either
void testNetworkCfg::configurationChange_withoutBand_hasNoBands() {
    FakeCore   core;
    Api        api(core.url());
    QSignalSpy connected(&api, &Api::connected);
    QVERIFY(connected.wait());

    cfgNetwork received;
    int        count = 0;
    QObject::connect(&api, &Api::cfgNetworkChanged, &api, [&](cfgNetwork config) {
        received = config;
        count++;
    });

    core.send(QStringLiteral(R"({"kind": "event", "msg": "configuration_change",
        "msg_data": {"new_state": {"network": {"wifi_enabled": true, "wifi": {"bands": ["auto", "b"]}}}}})"));
    QTRY_COMPARE(count, 1);

    QCOMPARE(received.wifi.bands, QStringList());
    QCOMPARE(received.wifi.band, QString());
}

// the msg_data of the 202 answer to a change from DHCP to a static address
static const char* kNetworkCfgPending = R"({"bt_enabled": false, "wifi_enabled": true,
    "wifi": {"band": "auto", "bands": ["b"], "dns_servers": ["192.168.1.1", "9.9.9.9"],
             "ipv4": {"address": "192.168.1.50", "gateway": "192.168.1.1", "netmask": "255.255.255.0"},
             "ipv4_apply": {"state": "PENDING", "updated_at": "2026-12-15T21:26:42.247432Z"},
             "ipv4_type": "STATIC", "ipv4_types": ["DHCP", "STATIC"], "ipv6_type": "AUTO", "ipv6_types": ["AUTO", "OFF"],
             "ntp_servers": ["ntp.example.lan"], "search_domains": ["lan"], "scan_interval_sec": 15}})";

static QVariantMap fromJson(const char* json) {
    return QJsonDocument::fromJson(json).toVariant().toMap();
}

void testNetworkCfg::parse_ipFields() {
    const cfgNetwork network = Api::parseNetworkCfg(fromJson(kNetworkCfgPending));

    QCOMPARE(network.wifi.ipv4Types, QStringList({"DHCP", "STATIC"}));
    QCOMPARE(network.wifi.ipv4Type, QStringLiteral("STATIC"));
    QCOMPARE(network.wifi.ipv4.address, QStringLiteral("192.168.1.50"));
    QCOMPARE(network.wifi.ipv4.netmask, QStringLiteral("255.255.255.0"));
    QCOMPARE(network.wifi.ipv4.gateway, QStringLiteral("192.168.1.1"));
    QCOMPARE(network.wifi.ipv4Apply.state, QStringLiteral("PENDING"));
    QCOMPARE(network.wifi.ipv4Apply.error, QString());
    QCOMPARE(network.wifi.ipv4Apply.updatedAt, QStringLiteral("2026-12-15T21:26:42.247432Z"));
    QCOMPARE(network.wifi.ipv6Types, QStringList({"AUTO", "OFF"}));
    QCOMPARE(network.wifi.ipv6Type, QStringLiteral("AUTO"));
    QCOMPARE(network.wifi.dnsServers, QStringList({"192.168.1.1", "9.9.9.9"}));
    QCOMPARE(network.wifi.ntpServers, QStringList({"ntp.example.lan"}));
    QCOMPARE(network.wifi.searchDomains, QStringList({"lan"}));
    // the other fields as before
    QCOMPARE(network.wifiEnabled, true);
    QCOMPARE(network.wifi.band, QStringLiteral("auto"));
    QCOMPARE(network.wifi.scanIntervalSec, 15);
}

// the first configuration_change of a change carries no ipv4_apply and no capability lists; the server lists are
// left out when they are empty, which is automatic
void testNetworkCfg::parse_missingIpFields() {
    const cfgNetwork network = Api::parseNetworkCfg(fromJson(R"({"bt_enabled": false, "wifi_enabled": true,
        "wifi": {"band": "auto", "bands": [], "ipv4_type": "DHCP", "ipv6_type": "AUTO", "scan_interval_sec": 15}})"));

    QCOMPARE(network.wifi.ipv4Type, QStringLiteral("DHCP"));
    QVERIFY(network.wifi.ipv4Types.isEmpty());
    QVERIFY(network.wifi.ipv6Types.isEmpty());
    QVERIFY(network.wifi.ipv4Apply.state.isEmpty());
    QVERIFY(network.wifi.ipv4.isEmpty());
    QVERIFY(network.wifi.dnsServers.isEmpty());
    QVERIFY(network.wifi.ntpServers.isEmpty());
    QVERIFY(network.wifi.searchDomains.isEmpty());
}

// values the UI does not know are kept as the core sent them (ADR 0018), the pages show a fallback
void testNetworkCfg::parse_unknownValues() {
    const cfgNetwork network = Api::parseNetworkCfg(fromJson(R"({"wifi": {"ipv4_type": "LINK_LOCAL",
        "ipv4_apply": {"state": "ROLLING_BACK", "error": "CABLE_EATEN"}, "ipv6_type": "STATIC"}})"));

    QCOMPARE(network.wifi.ipv4Type, QStringLiteral("LINK_LOCAL"));
    QCOMPARE(network.wifi.ipv4Apply.state, QStringLiteral("ROLLING_BACK"));
    QCOMPARE(network.wifi.ipv4Apply.error, QStringLiteral("CABLE_EATEN"));
    QCOMPARE(network.wifi.ipv6Type, QStringLiteral("STATIC"));
}

void testNetworkCfg::configurationChange_ipFields() {
    FakeCore   core;
    Api        api(core.url());
    QSignalSpy connected(&api, &Api::connected);
    QVERIFY(connected.wait());

    cfgNetwork received;
    int        count = 0;
    QObject::connect(&api, &Api::cfgNetworkChanged, &api, [&](cfgNetwork config) {
        received = config;
        count++;
    });

    core.send(QStringLiteral(R"({"kind": "event", "msg": "configuration_change", "msg_data": {"new_state":
        {"network": %1}}})")
                  .arg(QString::fromUtf8(kNetworkCfgPending)));
    QTRY_COMPARE(count, 1);

    QCOMPARE(received.wifi.ipv4Type, QStringLiteral("STATIC"));
    QCOMPARE(received.wifi.ipv4.address, QStringLiteral("192.168.1.50"));
    QCOMPARE(received.wifi.ipv4Apply.state, QStringLiteral("PENDING"));
    QCOMPARE(received.wifi.dnsServers, QStringList({"192.168.1.1", "9.9.9.9"}));
}

/**
 * One answer of a network configuration request, as respNetworkCfg() delivered it.
 */
struct NetworkCfgAnswer {
    int          reqId = 0;
    int          code = 0;
    QString      errorName;
    QString      message;
    QVariantList errors;
    cfgNetwork   config;
};

/**
 * An Api connected to a FakeCore that records every respNetworkCfg().
 */
struct Connection {
    FakeCore                core;
    Api                     api{core.url()};
    QList<NetworkCfgAnswer> answers;

    Connection() {
        QObject::connect(
            &api, &Api::respNetworkCfg, &api,
            [this](int reqId, int code, QString errorName, QString message, QVariantList errors, cfgNetwork config) {
                answers.append({reqId, code, errorName, message, errors, config});
            });
    }

    bool waitConnected() {
        QSignalSpy connected(&api, &Api::connected);
        return connected.wait();
    }

    void answer(int reqId, int code, const QString& msg, const QString& msgData) {
        core.send(QStringLiteral(R"({"kind": "resp", "req_id": %1, "code": %2, "msg": "%3", "msg_data": %4})")
                      .arg(reqId)
                      .arg(code)
                      .arg(msg, msgData));
    }
};

void testNetworkCfg::setNetworkIpCfg_sendsWifiOnly() {
    Connection c;
    QVERIFY(c.waitConnected());

    const int id = c.api.setNetworkIpCfg(QVariantMap{{"dns_servers", QStringList({"9.9.9.9"})}});
    QVERIFY(id > 0);
    QTRY_COMPARE(c.core.requests.size(), 1);

    const QVariantMap request = c.core.requests.first();
    QCOMPARE(request.value("msg").toString(), QStringLiteral("set_network_cfg"));
    QCOMPARE(request.value("id").toInt(), id);
    const QVariantMap msgData = request.value("msg_data").toMap();
    QCOMPARE(msgData.keys(), QStringList({"wifi"}));
    QCOMPARE(msgData.value("wifi").toMap(), QVariantMap({{"dns_servers", QStringList({"9.9.9.9"})}}));
}

void testNetworkCfg::setNetworkIpCfg_answer200() {
    Connection c;
    QVERIFY(c.waitConnected());

    int resultCount = 0;
    QObject::connect(&c.api, &Api::respResult, &c.api, [&](int, int, QString) { resultCount++; });

    const int id = c.api.setNetworkIpCfg(QVariantMap{{"ntp_servers", QStringList({"ntp.example.lan"})}});
    c.answer(id, 200, "network_cfg", QString::fromUtf8(kNetworkCfgPending).replace("PENDING", "APPLIED"));
    QTRY_COMPARE(c.answers.size(), 1);

    QCOMPARE(c.answers.first().reqId, id);
    QCOMPARE(c.answers.first().code, 200);
    QCOMPARE(c.answers.first().config.wifi.ntpServers, QStringList({"ntp.example.lan"}));
    QCOMPARE(c.answers.first().config.wifi.ipv4Apply.state, QStringLiteral("APPLIED"));
    // the common result is still emitted, as for every other network_cfg answer
    QTRY_COMPARE(resultCount, 1);
}

void testNetworkCfg::setNetworkIpCfg_answer202() {
    Connection c;
    QVERIFY(c.waitConnected());

    const int id = c.api.setNetworkIpCfg(QVariantMap{{"ipv4_type", "STATIC"}});
    c.answer(id, 202, "network_cfg", QString::fromUtf8(kNetworkCfgPending));
    QTRY_COMPARE(c.answers.size(), 1);

    QCOMPARE(c.answers.first().code, 202);
    QCOMPARE(c.answers.first().config.wifi.ipv4Type, QStringLiteral("STATIC"));
    QCOMPARE(c.answers.first().config.wifi.ipv4Apply.state, QStringLiteral("PENDING"));

    // a second answer to the same request is not delivered again
    c.answer(id, 202, "network_cfg", QString::fromUtf8(kNetworkCfgPending));
    QTest::qWait(100);
    QCOMPARE(c.answers.size(), 1);
}

void testNetworkCfg::setNetworkIpCfg_answer400WithErrors() {
    Connection c;
    QVERIFY(c.waitConnected());

    const int id = c.api.setNetworkIpCfg(QVariantMap{{"dns_servers", QStringList({"1.1.1.1", "300.1.1.1"})}});
    c.answer(id, 400, "result", R"({"code": "VALIDATION_ERROR", "message": "Invalid IP settings",
        "errors": [{"field": "dns_servers[1]", "field_errors": [{"code": "ipv4", "message": "Not an IPv4 address"}]},
                   {"field": "ipv4.gateway"}]})");
    QTRY_COMPARE(c.answers.size(), 1);

    const NetworkCfgAnswer answer = c.answers.first();
    QCOMPARE(answer.code, 400);
    QCOMPARE(answer.errorName, QStringLiteral("VALIDATION_ERROR"));
    QCOMPARE(answer.message, QStringLiteral("Invalid IP settings"));
    QCOMPARE(answer.errors.size(), 2);
    QCOMPARE(answer.errors.at(0).toMap().value("field").toString(), QStringLiteral("dns_servers[1]"));
    QCOMPARE(answer.errors.at(0).toMap().value("message").toString(), QStringLiteral("Not an IPv4 address"));
    QCOMPARE(answer.errors.at(1).toMap().value("field").toString(), QStringLiteral("ipv4.gateway"));
    QCOMPARE(answer.errors.at(1).toMap().value("message").toString(), QString());
}

void testNetworkCfg::setNetworkIpCfg_answer409() {
    Connection c;
    QVERIFY(c.waitConnected());

    const int id = c.api.setNetworkIpCfg(QVariantMap{{"ipv4_type", "STATIC"}});
    c.answer(id, 409, "result", R"({"code": "ADDRESS_IN_USE", "message": "Address 192.168.1.50 is in use"})");
    QTRY_COMPARE(c.answers.size(), 1);

    QCOMPARE(c.answers.first().code, 409);
    QCOMPARE(c.answers.first().errorName, QStringLiteral("ADDRESS_IN_USE"));
    QCOMPARE(c.answers.first().message, QStringLiteral("Address 192.168.1.50 is in use"));
    QVERIFY(c.answers.first().errors.isEmpty());
}

void testNetworkCfg::setNetworkIpCfg_timeOut() {
    qputenv("UC_UI_REQUEST_TIMEOUT", "200");
    Connection c;
    qunsetenv("UC_UI_REQUEST_TIMEOUT");
    QVERIFY(c.waitConnected());

    const int id = c.api.setNetworkIpCfg(QVariantMap{{"ipv4_type", "DHCP"}});
    QTRY_COMPARE(c.answers.size(), 1);
    QCOMPARE(c.answers.first().reqId, id);
    QCOMPARE(c.answers.first().code, 408);

    // the late answer is dropped
    c.answer(id, 202, "network_cfg", QString::fromUtf8(kNetworkCfgPending));
    QTest::qWait(100);
    QCOMPARE(c.answers.size(), 1);
}

void testNetworkCfg::setNetworkIpCfg_notSent() {
    Api api(QStringLiteral("ws://127.0.0.1:1/ws"));
    QCOMPARE(api.setNetworkIpCfg(QVariantMap{{"ipv4_type", "DHCP"}}), -1);
}

void testNetworkCfg::getNetworkCfg_answer() {
    Connection c;
    QVERIFY(c.waitConnected());

    const int id = c.api.getNetworkCfg();
    QTRY_COMPARE(c.core.requests.size(), 1);
    QCOMPARE(c.core.requests.first().value("msg").toString(), QStringLiteral("get_network_cfg"));

    c.answer(id, 200, "network_cfg", QString::fromUtf8(kNetworkCfgPending));
    QTRY_COMPARE(c.answers.size(), 1);
    QCOMPARE(c.answers.first().config.wifi.ipv4Apply.state, QStringLiteral("PENDING"));
}

void testNetworkCfg::wifiStatus_ipv4() {
    Connection c;
    QVERIFY(c.waitConnected());

    uc::core::WifiStatus received;
    int                  count = 0;
    QObject::connect(&c.api, &Api::wifiStatusChanged, &c.api, [&](int, int, uc::core::WifiStatus status) {
        received = status;
        count++;
    });

    c.answer(901, 200, "wifi_status", R"({"wpa_state": "COMPLETED", "ip_address": "192.168.2.57",
        "ipv4": {"source": "DHCP", "address": "192.168.2.57", "netmask": "255.255.255.0", "gateway": "192.168.2.1",
                 "dns_servers": ["192.168.2.1"], "search_domains": ["lan"], "ntp_servers": []}})");
    QTRY_COMPARE(count, 1);

    QVERIFY(received.ipv4.valid);
    QCOMPARE(received.ipv4.source, QStringLiteral("DHCP"));
    QCOMPARE(received.ipv4.address, QStringLiteral("192.168.2.57"));
    QCOMPARE(received.ipv4.netmask, QStringLiteral("255.255.255.0"));
    QCOMPARE(received.ipv4.gateway, QStringLiteral("192.168.2.1"));
    QCOMPARE(received.ipv4.dnsServers, QStringList({"192.168.2.1"}));
    QCOMPARE(received.ipv4.searchDomains, QStringList({"lan"}));
    QCOMPARE(received.ipv4.ntpServers, QStringList());
    QCOMPARE(received.ipAddress, QStringLiteral("192.168.2.57"));
}

void testNetworkCfg::wifiStatus_withoutIpv4() {
    Connection c;
    QVERIFY(c.waitConnected());

    uc::core::WifiStatus received;
    received.ipv4.valid = true;
    int count = 0;
    QObject::connect(&c.api, &Api::wifiStatusChanged, &c.api, [&](int, int, uc::core::WifiStatus status) {
        received = status;
        count++;
    });

    c.answer(902, 200, "wifi_status", R"({"wpa_state": "DISCONNECTED"})");
    QTRY_COMPARE(count, 1);
    QVERIFY(!received.ipv4.valid);
}

void testNetworkCfg::networkChange_online() {
    Connection c;
    QVERIFY(c.waitConnected());

    bool                 online = false;
    uc::core::Ipv4Status ipv4;
    int                  count = 0;
    QObject::connect(&c.api, &Api::networkChanged, &c.api, [&](bool isOnline, uc::core::Ipv4Status status) {
        online = isOnline;
        ipv4 = status;
        count++;
    });

    c.core.send(QStringLiteral(R"({"kind": "event", "msg": "network_change", "cat": "REMOTE", "msg_data": {
        "state": "ONLINE", "ipv4": {"source": "STATIC", "address": "192.168.1.50", "netmask": "255.255.255.0",
        "gateway": "192.168.1.1", "dns_servers": ["192.168.1.1"], "ntp_servers": [], "search_domains": []}}})"));
    QTRY_COMPARE(count, 1);

    QVERIFY(online);
    QVERIFY(ipv4.valid);
    QCOMPARE(ipv4.source, QStringLiteral("STATIC"));
    QCOMPARE(ipv4.address, QStringLiteral("192.168.1.50"));
    QCOMPARE(ipv4.gateway, QStringLiteral("192.168.1.1"));
}

void testNetworkCfg::networkChange_onlineWithoutIpv4() {
    Connection c;
    QVERIFY(c.waitConnected());

    bool                 online = false;
    uc::core::Ipv4Status ipv4;
    ipv4.valid = true;
    int count = 0;
    QObject::connect(&c.api, &Api::networkChanged, &c.api, [&](bool isOnline, uc::core::Ipv4Status status) {
        online = isOnline;
        ipv4 = status;
        count++;
    });

    c.core.send(QStringLiteral(R"({"kind": "event", "msg": "network_change", "msg_data": {"state": "ONLINE"}})"));
    QTRY_COMPARE(count, 1);
    QVERIFY(online);
    QVERIFY(!ipv4.valid);
}

// an address that comes with another state than ONLINE is not in effect
void testNetworkCfg::networkChange_offline() {
    Connection c;
    QVERIFY(c.waitConnected());

    bool                 online = true;
    uc::core::Ipv4Status ipv4;
    ipv4.valid = true;
    int count = 0;
    QObject::connect(&c.api, &Api::networkChanged, &c.api, [&](bool isOnline, uc::core::Ipv4Status status) {
        online = isOnline;
        ipv4 = status;
        count++;
    });

    c.core.send(QStringLiteral(R"({"kind": "event", "msg": "network_change", "msg_data": {"state": "OFFLINE",
        "ipv4": {"source": "DHCP", "address": "192.168.2.57", "netmask": "255.255.255.0"}}})"));
    QTRY_COMPARE(count, 1);
    QVERIFY(!online);
    QVERIFY(!ipv4.valid);
}

QTEST_GUILESS_MAIN(testNetworkCfg)
#include "test_network_cfg.moc"

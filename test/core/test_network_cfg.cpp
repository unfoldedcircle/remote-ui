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
 * sends today reaches the UI with the same values on both paths.
 */
class testNetworkCfg : public QObject {
    Q_OBJECT

 private slots:
    void initTestCase();

    void getConfig_networkFields();
    void configurationChange_networkFields();
    void configurationChange_withoutBand_hasNoBands();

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

QTEST_GUILESS_MAIN(testNetworkCfg)
#include "test_network_cfg.moc"

// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

// Config on a core on a local WebSocket: what a control bound to a setting shows after the core accepted or refused a
// change.

#include <QPointer>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QSignalSpy>
#include <QWebSocket>
#include <QWebSocketServer>
#include <QtTest>

#include "config/config.h"
#include "core/core.h"
#include "ui/notification.h"

using uc::Config;

namespace {

/// Authenticates the UI, reports a sound effects volume of 50 and accepts or refuses every set_sound_cfg.
class FakeCore {
 public:
    FakeCore() {
        QObject::connect(&m_server, &QWebSocketServer::newConnection, [this] {
            m_socket = m_server.nextPendingConnection();
            QObject::connect(m_socket.data(), &QWebSocket::textMessageReceived,
                             [this](const QString& message) { onMessage(message); });
            m_socket->sendTextMessage(QStringLiteral(R"({"kind": "event", "msg": "auth_required", "msg_data": {}})"));
        });
        m_server.listen(QHostAddress::LocalHost);
    }

    QString url() const { return QStringLiteral("ws://127.0.0.1:%1/ws").arg(m_server.serverPort()); }

    void reportSound() {
        const QVariantMap sound{{"enabled", true}, {"volume", 50}};
        sendJson({{"kind", "event"},
                  {"msg", "configuration_change"},
                  {"msg_data", QVariantMap{{"new_state", QVariantMap{{"sound", sound}}}}}});
    }

    bool refuse = false;

 private:
    void sendJson(const QVariantMap& map) {
        m_socket->sendTextMessage(QString::fromUtf8(QJsonDocument::fromVariant(map).toJson()));
    }

    void onMessage(const QString& message) {
        const QVariantMap request = QJsonDocument::fromJson(message.toUtf8()).toVariant().toMap();
        const QString     msg = request.value("msg").toString();
        const QVariant    id = request.value("id");
        if (msg == QLatin1String("auth")) {
            sendJson({{"kind", "resp"}, {"req_id", id}, {"code", 200}, {"msg", "authentication"}});
        } else if (msg == QLatin1String("set_sound_cfg") && refuse) {
            sendJson({{"kind", "resp"},
                      {"req_id", id},
                      {"code", 400},
                      {"msg", "result"},
                      {"msg_data", QVariantMap{{"code", "BAD_REQUEST"}, {"message", "Invalid volume"}}}});
        } else if (msg == QLatin1String("set_sound_cfg")) {
            sendJson({{"kind", "resp"}, {"req_id", id}, {"code", 200}, {"msg", "sound_cfg"}});
        }
    }

    QWebSocketServer     m_server{QStringLiteral("core"), QWebSocketServer::NonSecureMode};
    QPointer<QWebSocket> m_socket;
};

}  // namespace

class testConfig : public QObject {
    Q_OBJECT

 private slots:
    void initTestCase();
    void init();
    void cleanup();

    void soundVolumeFollowsTheCore_data();
    void soundVolumeFollowsTheCore();
    void soundVolumeWithoutAConnectionGoesBack();

 private:
    // the token the UI authenticates with (UC_TOKEN_PATH)
    QTemporaryFile                       token;
    QScopedPointer<FakeCore>             core;
    QScopedPointer<uc::ui::Notification> notification;
    QScopedPointer<uc::core::Api>        api;
    QScopedPointer<Config>               config;
    QQmlEngine                           engine;
    // a control bound to the volume, like the slider of the settings page
    QScopedPointer<QObject> control;
};

void testConfig::initTestCase() {
    QVERIFY(token.open());
    token.write("token");
    token.flush();
    qputenv("UC_TOKEN_PATH", QFile::encodeName(token.fileName()));
}

void testConfig::init() {
    core.reset(new FakeCore);
    notification.reset(new uc::ui::Notification);
    api.reset(new uc::core::Api(core->url()));
    QSignalSpy connected(api.data(), &uc::core::Api::connected);
    config.reset(new Config(api.data()));
    QTRY_COMPARE(connected.count(), 1);
    core->reportSound();
    QTRY_COMPARE(config->getSoundVolume(), 50);

    engine.rootContext()->setContextProperty("testedConfig", config.data());
    QQmlComponent component(&engine);
    component.setData("import QtQml 2.15\nQtObject { property int value: testedConfig.soundVolume }", QUrl());
    control.reset(component.create());
    QVERIFY2(control, qPrintable(component.errorString()));
    QCOMPARE(control->property("value").toInt(), 50);
}

void testConfig::cleanup() {
    control.reset();
    config.reset();
    api.reset();
    notification.reset();
    core.reset();
}

void testConfig::soundVolumeFollowsTheCore_data() {
    QTest::addColumn<bool>("refuse");
    QTest::addColumn<int>("expected");

    QTest::newRow("accepted") << false << 20;
    QTest::newRow("refused") << true << 50;
}

void testConfig::soundVolumeFollowsTheCore() {
    QFETCH(bool, refuse);
    QFETCH(int, expected);

    core->refuse = refuse;
    QSignalSpy notifications(notification.data(), &uc::ui::Notification::notificationCreated);
    QSignalSpy changed(config.data(), &Config::soundVolumeChanged);
    // the user drags the slider
    control->setProperty("value", 20);
    config->setSoundVolume(20);

    QTRY_COMPARE(changed.count(), 1);
    QCOMPARE(config->getSoundVolume(), expected);
    QCOMPARE(control->property("value").toInt(), expected);
    QCOMPARE(notifications.count(), refuse ? 1 : 0);
}

void testConfig::soundVolumeWithoutAConnectionGoesBack() {
    core.reset();
    QTRY_VERIFY(api->setSoundCfg(true, 50) < 0);
    control->setProperty("value", 20);
    config->setSoundVolume(20);
    QCOMPARE(config->getSoundVolume(), 50);
    QCOMPARE(control->property("value").toInt(), 50);
}

QTEST_MAIN(testConfig)

#include "test_config.moc"

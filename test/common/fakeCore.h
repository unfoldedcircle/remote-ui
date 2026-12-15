// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QJsonDocument>
#include <QPointer>
#include <QVariantMap>
#include <QWebSocket>
#include <QWebSocketServer>
#include <functional>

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
                if (onRequest) {
                    onRequest(request);
                }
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

    // answers a request in the same message: an id, msg and msg_data of the response
    void answer(int reqId, int code, const QString& msg, const QString& msgData) {
        send(QStringLiteral(R"({"kind": "resp", "req_id": %1, "code": %2, "msg": "%3", "msg_data": %4})")
                 .arg(reqId)
                 .arg(code)
                 .arg(msg, msgData));
    }

    // every request except the authentication, in order
    QList<QVariantMap> requests;
    // called for every request after it was recorded, e.g. to answer it at once
    std::function<void(const QVariantMap& request)> onRequest;

 private:
    QWebSocketServer     m_server{QStringLiteral("core"), QWebSocketServer::NonSecureMode};
    QPointer<QWebSocket> m_socket;
};

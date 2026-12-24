// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QList>
#include <QObject>
#include <QPair>
#include <QVariantMap>

#include "ui/entity/holdableEntity.h"

/// a command an entity handed over for sending: its `cmd_id` and params, see heldCmd() for the UI's own commands
using Sent = QPair<QString, QVariantMap>;

/// the `cmd_id` of a repeat or a stop the UI built for a held press (HoldableEntity::heldCommand)
inline QString heldCmd(const QString& cmdId) {
    return QStringLiteral("held ") + cmdId;
}

/// Records the commands of an entity in their order, whichever of its two signals carries them.
class CommandRecorder : public QObject {
 public:
    explicit CommandRecorder(uc::ui::entity::HoldableEntity* entity) : m_entityId(entity->getId()) {
        connect(entity, &uc::ui::entity::Base::command, this,
                [this](const QString& id, const QString& cmd, const QVariantMap& params) { add(id, cmd, params); });
        connect(entity, &uc::ui::entity::HoldableEntity::heldCommand, this,
                [this](const QString& id, const QString& cmd, const QVariantMap& params) {
                    add(id, heldCmd(cmd), params);
                });
    }

    int  count() const { return m_sent.size(); }
    bool isEmpty() const { return m_sent.isEmpty(); }
    Sent last() const { return m_sent.last(); }

    /// the commands since the last call
    QList<Sent> take() {
        QList<Sent> sent;
        sent.swap(m_sent);
        return sent;
    }

 private:
    void add(const QString& id, const QString& cmd, const QVariantMap& params) {
        m_sent.append(id == m_entityId ? Sent(cmd, params) : Sent(QStringLiteral("<wrong entity>"), QVariantMap()));
    }

    QString     m_entityId;
    QList<Sent> m_sent;
};

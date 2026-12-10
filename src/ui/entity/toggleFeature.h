// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>

namespace uc {
namespace ui {
namespace entity {

/**
 * The toggle-capable features of a toggle item on an activity or remote page (ToggleWidget.qml): which entity
 * features a toggle can show, when it is on, and which command changes it.
 *
 * - switch, light: on_off, on when ON; toggle, else on / off.
 * - media_player: on_off, on when ON, PLAYING, PAUSED, BUFFERING or STANDBY; toggle, else on / off; needs on_off.
 * - media_player: mute, on when muted; mute_toggle, else mute / unmute; needs mute_toggle, or mute and unmute.
 * - media_player: shuffle, on when shuffle; shuffle with the opposite value; needs shuffle.
 * - climate: on_off, on when not OFF; on / off; needs on_off.
 * - remote: on_off, on when ON; toggle, else on / off; needs on_off.
 *
 * Every other state is off. The toggle command is only sent to an entity with the feature of that name; otherwise the
 * command follows the state the widget shows, not the entity state, which is still the old one between the command
 * result and the entity change event. The class holds no state.
 *
 * @see https://github.com/unfoldedcircle/core-api/blob/main/doc/ui-widgets.md#toggle
 */
class ToggleFeature : public QObject {
    Q_OBJECT

 public:
    enum Support {
        Unsupported,
        Supported,
        // the feature needs entity features which are not loaded yet: fetch the entity, then ask again
        FeaturesUnknown
    };
    Q_ENUM(Support)

    explicit ToggleFeature(QObject* parent = nullptr);

    /**
     * @brief The feature of the item: `on_off` for a missing or `default` feature, otherwise the value as given.
     */
    Q_INVOKABLE static QString resolve(const QString& feature);

    /**
     * @brief Whether the feature of the entity can be shown and switched.
     * @param entity a uc::ui::entity::Base, nullptr is unsupported
     * @return a Support value
     */
    Q_INVOKABLE static int support(QObject* entity, const QString& feature);

    /**
     * @brief Whether the entity is on for the feature. An unsupported feature is off.
     */
    Q_INVOKABLE static bool isOn(QObject* entity, const QString& feature);

    /**
     * @brief The command that changes the feature from the state shown.
     * @param shownOn the state the widget shows
     * @return `command`, with the entity type prefix as the entity controller takes it (`light.toggle`), and
     * `params`; an empty map for an unsupported feature
     */
    Q_INVOKABLE static QVariantMap command(QObject* entity, const QString& feature, bool shownOn);

    /**
     * @brief Whether the entity reports its state after a command. A switch with the option `readable` false does
     * not: its widget keeps the state shown after a tap.
     */
    Q_INVOKABLE static bool reportsState(QObject* entity);
};

}  // namespace entity
}  // namespace ui
}  // namespace uc

// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QString>
#include <QStringList>

namespace uc {
namespace ui {

/**
 * @brief true if a held physical button repeats a command that its receiver has no rule for: volume, the d-pad
 * directions and channel. Every other button sends such a command once per press, on every screen.
 *
 * Remotes and media players decide by the command instead (HoldableEntity::repeatingCommand()), except for the entity
 * commands of an IR remote.
 * @param button the button name, e.g. "VOLUME_UP"
 */
inline bool isRepeatingButton(const QString &button) {
    static const QStringList kButtons{QStringLiteral("VOLUME_UP"),  QStringLiteral("VOLUME_DOWN"),
                                      QStringLiteral("DPAD_UP"),    QStringLiteral("DPAD_DOWN"),
                                      QStringLiteral("DPAD_LEFT"),  QStringLiteral("DPAD_RIGHT"),
                                      QStringLiteral("CHANNEL_UP"), QStringLiteral("CHANNEL_DOWN")};
    return kButtons.contains(button);
}

}  // namespace ui
}  // namespace uc

// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "holdableEntity.h"

#include <QSet>

#include "../../logging.h"

namespace uc {
namespace ui {
namespace entity {

namespace {

/// true if repeating the command is no use to an entity that takes every repeat as one more press: it would toggle the
/// device, open and close a menu, or run into the double press of e.g. HOME. The rule goes by the name, the same for an
/// entity command and a simple command. The documentation of the Core-API lists these names: keep both in step.
bool isSinglePressCommand(const QString &command) {
    static const QSet<QString> kNames{
        // playback
        QStringLiteral("PLAY_PAUSE"), QStringLiteral("PLAY"), QStringLiteral("PAUSE"), QStringLiteral("STOP"),
        QStringLiteral("NEXT"), QStringLiteral("PREVIOUS"), QStringLiteral("RECORD"), QStringLiteral("MY_RECORDINGS"),
        QStringLiteral("LIVE"), QStringLiteral("EJECT"), QStringLiteral("OPEN_CLOSE"), QStringLiteral("AUDIO_TRACK"),
        QStringLiteral("SUBTITLE"), QStringLiteral("CLEAR_PLAYLIST"),
        // navigation
        QStringLiteral("CURSOR_ENTER"), QStringLiteral("HOME"), QStringLiteral("BACK"), QStringLiteral("EXIT"),
        QStringLiteral("MENU"), QStringLiteral("CONTEXT_MENU"), QStringLiteral("GUIDE"), QStringLiteral("INFO"),
        QStringLiteral("SETTINGS"),
        // digits
        QStringLiteral("DIGIT_0"), QStringLiteral("DIGIT_1"), QStringLiteral("DIGIT_2"), QStringLiteral("DIGIT_3"),
        QStringLiteral("DIGIT_4"), QStringLiteral("DIGIT_5"), QStringLiteral("DIGIT_6"), QStringLiteral("DIGIT_7"),
        QStringLiteral("DIGIT_8"), QStringLiteral("DIGIT_9"),
        // colour buttons
        QStringLiteral("FUNCTION_RED"), QStringLiteral("FUNCTION_GREEN"), QStringLiteral("FUNCTION_YELLOW"),
        QStringLiteral("FUNCTION_BLUE"), QStringLiteral("RED"), QStringLiteral("GREEN"), QStringLiteral("YELLOW"),
        QStringLiteral("BLUE")};
    static const QString kEntityPrefix = QStringLiteral("MEDIA_PLAYER.");

    QString name = command.trimmed().toUpper();
    if (name.startsWith(kEntityPrefix)) {
        name.remove(0, kEntityPrefix.size());
    }

    return kNames.contains(name) || name.contains(QLatin1String("POWER")) || name.contains(QLatin1String("MUTE")) ||
           name.contains(QLatin1String("TOGGLE")) || name.startsWith(QLatin1String("APP_")) ||
           name.startsWith(QLatin1String("INPUT_")) || name.startsWith(QLatin1String("MODE_")) ||
           name.endsWith(QLatin1String("_LONG"));
}

}  // namespace

HoldableEntity::HoldableEntity(const QString &id, QVariantMap nameI18n, const QString &language, const QString &icon,
                               const QString &area, Type type, bool enabled, QVariantMap attributes,
                               const QString &integrationId, QObject *parent)
    : Base(id, nameI18n, language, icon, area, type, enabled, attributes, integrationId, false, parent) {
    m_touchTimer.setSingleShot(true);
    connect(&m_touchTimer, &QTimer::timeout, this, &HoldableEntity::onTouchTimer);
}

void HoldableEntity::mappedButtonPressed(const QString &button, const QString &cmdId, const QVariantMap &params,
                                         bool hasLongPress) {
    // a press whose release was lost
    abandonButton(button);

    if (hasLongPress) {
        // the button is released already: a tap
        emit command(m_id, cmdId, params);
        return;
    }

    HeldButton held;
    held.configured = Command{cmdId, params};
    held.holdCommand = holdCommand(cmdId, params);

    const bool      powerButton = button == QLatin1String("POWER");
    const PressForm form = pressForm(button, cmdId, params);
    held.tapAtRelease = powerButton || form.tapAtRelease;
    held.repeats = !powerButton && form.repeats;
    m_heldButtons.insert(button, held);

    if (held.tapAtRelease) {
        qCDebug(lcEntity()) << "Command waits for the release or the first auto-repeat:" << m_id << button << cmdId;
        return;
    }

    emit command(m_id, cmdId, params);
}

void HoldableEntity::mappedButtonRepeated(const QString &button) {
    auto it = m_heldButtons.find(button);
    if (it == m_heldButtons.end() || !it->repeats) {
        return;
    }

    it->repeated = true;

    // a copy: a handler may release the button
    const HeldButton held = *it;
    if (held.holdCommand.isEmpty()) {
        emit command(m_id, held.configured.cmdId, held.configured.params);
    } else {
        emitRepeat(held.holdCommand);
    }
}

void HoldableEntity::mappedButtonReleased(const QString &button) {
    auto it = m_heldButtons.constFind(button);
    if (it == m_heldButtons.constEnd()) {
        return;
    }

    if (it->repeated || !it->tapAtRelease) {
        abandonButton(button);
        return;
    }

    const HeldButton held = m_heldButtons.take(button);
    emit             command(m_id, held.configured.cmdId, held.configured.params);
}

void HoldableEntity::endHeldButtons() {
    const QStringList buttons = m_heldButtons.keys();
    for (const QString &button : buttons) {
        abandonButton(button);
    }
}

void HoldableEntity::abandonButton(const QString &button) {
    const HeldButton held = m_heldButtons.take(button);
    if (held.repeated && !held.holdCommand.isEmpty()) {
        emitStop(held.holdCommand);
    }
}

void HoldableEntity::touchPressed(const QString &touchId, const QString &cmdId, const QVariantMap &params) {
    // one finger at a time: a touch that is still running ends first
    endTouch();
    m_touchEndedHoldId.clear();

    const QString command = repeatingCommand(cmdId, params);
    if (command.isEmpty()) {
        return;
    }

    m_touchId = touchId;
    m_touchCommand = command;
    m_touchHeld = false;
    m_touchTimer.start(kTouchHoldDelayMs);
}

bool HoldableEntity::touchReleased(const QString &touchId) {
    if (!m_touchId.isEmpty() && touchId == m_touchId) {
        return endTouch();
    }

    // the hold of this touch already ended without its release
    if (!m_touchEndedHoldId.isEmpty() && touchId == m_touchEndedHoldId) {
        m_touchEndedHoldId.clear();
        return true;
    }
    return false;
}

void HoldableEntity::touchCanceled(const QString &touchId) {
    if (!m_touchId.isEmpty() && touchId == m_touchId) {
        endTouch();
    }
    if (touchId == m_touchEndedHoldId) {
        m_touchEndedHoldId.clear();
    }
}

void HoldableEntity::cancelTouch() {
    const QString touchId = m_touchId;
    if (endTouch()) {
        qCDebug(lcEntity()) << "Touch hold ended without its release:" << m_id << touchId;
        m_touchEndedHoldId = touchId;
    }
}

QString HoldableEntity::repeatingCommand(const QString &cmdId, const QVariantMap &params) {
    if (isPowerCommand(cmdId, params)) {
        return QString();
    }

    const QString command = holdCommand(cmdId, params);
    return takesHold() || !isSinglePressCommand(command) ? command : QString();
}

HoldableEntity::PressForm HoldableEntity::pressForm(const QString &button, const QString &cmdId,
                                                    const QVariantMap &params) {
    Q_UNUSED(button)
    return PressForm{true, !repeatingCommand(cmdId, params).isEmpty()};
}

void HoldableEntity::onTouchTimer() {
    if (m_touchId.isEmpty()) {
        return;
    }

    // a failsafe: a hold whose release is lost ends after the limit
    if (m_touchHeld && m_touchHeldFor.elapsed() >= m_touchHoldMaxMs) {
        qCWarning(lcEntity()) << "Touch hold reached its limit of" << m_touchHoldMaxMs << "ms:" << m_id << m_touchId;
        cancelTouch();
        return;
    }

    // restart first: a handler of the repeat may end the touch and stop the timer
    m_touchTimer.start(kTouchRepeatPeriodMs);

    // copies: a handler may end the touch and clear the members
    const QString touchId = m_touchId;
    const QString command = m_touchCommand;

    const bool started = !m_touchHeld;
    if (started) {
        m_touchHeld = true;
        m_touchHeldFor.start();
        qCDebug(lcEntity()) << "Touch hold started:" << m_id << touchId << command;
    }

    // the first repeat goes out before the hold start is announced: a release in a handler of it ends a hold that
    // has really started
    emitRepeat(command);

    if (started && m_touchId == touchId) {
        emit touchHoldStarted(touchId);
    }
}

bool HoldableEntity::endTouch() {
    if (m_touchId.isEmpty()) {
        return false;
    }

    m_touchTimer.stop();

    const QString command = m_touchCommand;
    const bool    held = m_touchHeld;

    m_touchId.clear();
    m_touchCommand.clear();
    m_touchHeld = false;

    if (held) {
        emitStop(command);
    }
    return held;
}

void HoldableEntity::emitRepeat(const QString &command) {
    const Command repeat = heldRepeat(command);
    emit          heldCommand(m_id, repeat.cmdId, repeat.params, repeatsWaitForAnswer());
}

void HoldableEntity::emitStop(const QString &command) {
    emit heldCommand(m_id, stopCommand(), QVariantMap{{QStringLiteral("command"), command}}, false);
}

bool HoldableEntity::isPowerCommand(const QString &cmdId, const QVariantMap &params) const {
    const QString command = holdCommand(cmdId, params);
    // an entity command such as media_player.toggle by its name without the entity type
    const QString name = (command.isEmpty() ? cmdId : command).section(QLatin1Char('.'), -1).toLower();
    return name == QLatin1String("on") || name == QLatin1String("off") || name == QLatin1String("toggle") ||
           name.contains(QLatin1String("power"));
}

}  // namespace entity
}  // namespace ui
}  // namespace uc

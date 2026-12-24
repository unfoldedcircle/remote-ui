// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QElapsedTimer>
#include <QHash>
#include <QTimer>

#include "entity.h"

namespace uc {
namespace ui {
namespace entity {

/**
 * @brief An entity whose commands can be held by a physical button or by a touch on a page button: a remote and a
 * media player.
 *
 * The receiving entity decides what a held button sends, never the screen. Every place that sends a key or a held
 * touch to such an entity forwards the press, the auto-repeats and the release to it:
 * - A receiver that takes a tap or a hold (isTapOrHold()) gets nothing at the press: released before the first
 *   auto-repeat the command is sent once (the tap), held only the repeats and the stop are sent.
 * - Every other receiver gets the command at the press, and repeats only for a repeating button
 *   (isRepeatingButton()).
 * - Once a repeat went out, the repeats carry `press: true` and the release sends the entity's `stop_send`, whether
 *   or not the entity has the feature `press_and_hold`: the core drops both for an entity that doesn't take them.
 * - A power command and the POWER button are always a tap: the command is sent once, without a repeat or a stop. The
 *   POWER button sends it at the release, any other button when the receiver's tap is sent.
 *
 * The press decides the form of the whole press, up to its release.
 *
 * A command as configured is emitted with command(), the repeats and the stop of a hold with heldCommand().
 */
class HoldableEntity : public Base {
    Q_OBJECT

 public:
    /**
     * @brief The press of a physical button.
     * @param button the physical button, e.g. "NEXT"
     * @param cmdId the short-press `cmd_id`
     * @param params the short-press `params`
     * @param hasLongPress the button also has a long-press action. ButtonNavigation then calls the press at the
     * release and never an auto-repeat: the command is sent once.
     */
    Q_INVOKABLE void mappedButtonPressed(const QString &button, const QString &cmdId, const QVariantMap &params,
                                         bool hasLongPress);
    /**
     * @brief An auto-repeat of a held button.
     */
    Q_INVOKABLE void mappedButtonRepeated(const QString &button);
    /**
     * @brief The release of a button: ends a hold with its stop, or sends the tap that waited for the release.
     */
    Q_INVOKABLE void mappedButtonReleased(const QString &button);
    /**
     * @brief Ends every held button whose release will not arrive, e.g. because the screen closes: a hold with its
     * stop, a press that did not repeat with nothing.
     */
    void endHeldButtons();

    /**
     * @brief A finger on a page button of this entity, on its own screen or in an activity.
     *
     * Nothing is sent: a touch can still turn into a page swipe, and a tap is sent by the button itself at the release.
     * If the command repeats (touchHoldCommand()), the hold starts kTouchHoldDelayMs after the touch-down with
     * touchHoldStarted() and the repeats of a held button, one every kTouchRepeatPeriodMs. A hold ends at the latest
     * after kTouchHoldMaxMs. A touch on another page button first cancels the current one.
     *
     * @param touchId identifies the page button
     * @param cmdId the button's `cmd_id`
     * @param params the button's `params`
     */
    Q_INVOKABLE void touchPressed(const QString &touchId, const QString &cmdId, const QVariantMap &params);
    /**
     * @brief The finger was lifted: a started hold ends like the release of a held button.
     * @return true if this touch had a hold, ended now or before (cancelTouch(), the hold limit): the button must not
     * send its tap
     */
    Q_INVOKABLE bool touchReleased(const QString &touchId);
    /**
     * @brief The touch turned into a page swipe before its hold started, or its button disappeared: a started hold
     * ends like a release, and no tap is sent.
     */
    Q_INVOKABLE void touchCanceled(const QString &touchId);
    /**
     * @brief Ends the touch hold, whichever button it belongs to. Touch input is discarded from now on (low power, a
     * blocking wait), so the button would never see its release.
     */
    void cancelTouch();

    /**
     * @return the command a held page button repeats, or an empty string if the button only taps: holdCommand()
     * without the power commands
     */
    QString touchHoldCommand(const QString &cmdId, const QVariantMap &params) const;

    // Touch hold of a page button: the first repeat after the delay, then one every period. The same as the remote's
    // key repeat (firmware repeat-delay=600:repeat-rate=150), so a long touch feels like a long key press. The only
    // place these values are read from.
    static constexpr int kTouchHoldDelayMs = 600;
    static constexpr int kTouchRepeatPeriodMs = 150;
    // A failsafe: a touch hold whose release is lost must not repeat forever. A physical button has no limit.
    static constexpr int kTouchHoldMaxMs = 30000;

    // shortens the hold limit, for unit tests only
    void setTouchHoldMaxMs(int ms) { m_touchHoldMaxMs = ms; }

 signals:
    // A repeat or the stop of a held button or touch. It is stale the moment it fails, so unlike a command() it is
    // never held back as a duplicate, never sent again and fails silently.
    void heldCommand(QString entityId, QString command, QVariantMap params);
    // the touch on a page button became a hold: its first repeat is being sent
    void touchHoldStarted(const QString &touchId);

 protected:
    struct Command {
        QString     cmdId;
        QVariantMap params;
    };

    HoldableEntity(const QString &id, QVariantMap nameI18n, const QString &language, const QString &icon,
                   const QString &area, Type type, bool enabled, QVariantMap attributes, const QString &integrationId,
                   QObject *parent);

    /**
     * @return the command a held press repeats with `press` and names in its stop, or an empty string for a command
     * that is only sent as configured, such as a sequence or a command with its own params
     */
    virtual QString holdCommand(const QString &cmdId, const QVariantMap &params) const = 0;
    /// true if the entity takes a tap or a hold: the only place that asks for `press_and_hold`
    virtual bool takesTapOrHold() = 0;
    /// true if a button with this command is a tap or a hold on an entity that takes them
    virtual bool isTapOrHold(const QString &cmdId, const QVariantMap &params) {
        return takesTapOrHold() && !holdCommand(cmdId, params).isEmpty();
    }
    /// the repeat of a held command, a result of holdCommand()
    virtual Command heldRepeat(const QString &command) = 0;
    /// the entity's stop command
    virtual QString stopCommand() const = 0;

 private:
    struct HeldButton {
        Command configured;
        QString holdCommand;
        bool    tapAtRelease = false;
        bool    repeats = false;
        bool    repeated = false;
    };

    // a power command is recognised by its name: command names of integrations are free text
    static bool isPowerCommand(const QString &command);

    void emitRepeat(const QString &command);
    void emitStop(const QString &command);
    // ends a press without its release
    void abandonButton(const QString &button);

    void onTouchTimer();
    // ends the current touch; returns whether its hold had started
    bool endTouch();

    // the physical buttons that are down
    QHash<QString, HeldButton> m_heldButtons;

    // the page button touched now, if its command repeats, and the command its hold repeats
    QString       m_touchId;
    QString       m_touchCommand;
    bool          m_touchHeld = false;
    QTimer        m_touchTimer;
    QElapsedTimer m_touchHeldFor;
    int           m_touchHoldMaxMs = kTouchHoldMaxMs;
    // a touch whose hold ended before its release: its release must not send a tap
    QString m_touchEndedHoldId;
};

}  // namespace entity
}  // namespace ui
}  // namespace uc

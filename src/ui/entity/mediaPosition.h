// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QVariant>
#include <QtGlobal>
#include <optional>

namespace uc {
namespace ui {
namespace entity {

/**
 * The position a media player shows, derived from the position the core reported, its timestamp
 * (`media_position_updated_at`) and the playback state.
 *
 * While the player plays, the shown position is the reported position, plus its age on arrival, plus the time passed
 * since its arrival, within 0 and the duration. In every other state it stands still. The age is the remote's wall
 * clock at arrival minus the timestamp; from then on only the boot clock counts, which includes standby, so a wall
 * clock that is set later does not move the position.
 *
 * The clocks are passed in, in milliseconds: `bootMs` on a clock that keeps counting during standby, `wallMs` since
 * the epoch. Durations are in whole seconds, as the core reports them.
 */
class MediaPosition {
 public:
    enum class TimestampStatus { Missing, Valid, Malformed };

    /**
     * Reads `media_position_updated_at`, an ISO 8601 date-time; a value without a time zone is UTC.
     * A null or invalid value is Missing; any other value that is not a date-time is Malformed.
     * @param msecsSinceEpoch set for a Valid value
     */
    static TimestampStatus parseTimestamp(const QVariant &value, qint64 *msecsSinceEpoch);

    /// The remote's clock that keeps counting during standby, in milliseconds: CLOCK_BOOTTIME on Linux, a
    /// QElapsedTimer elsewhere.
    static qint64 bootClockMs();

    /**
     * Applies the position and the timestamp of one message from the core. A message that reports the position and
     * the timestamp reported last again leaves the shown position alone, as does a position without a timestamp that
     * is the one shown. A timestamp without a position applies to the position reported last.
     * @param positionMs the reported position, none if the message carried no position
     * @param timestampMs the timestamp of a usable `media_position_updated_at`, none if the message carried none
     */
    void report(std::optional<qint64> positionMs, std::optional<qint64> timestampMs, int durationS, qint64 bootMs,
                qint64 wallMs);

    /// Freezes the shown position when the player leaves Playing, and lets it advance from there when it plays.
    void setPlaying(bool playing, int durationS, qint64 bootMs);

    /// The position to show in whole seconds
    int shownSeconds(int durationS, qint64 bootMs) const;

    /// Forgets the reported position: shown is 0, the player stands still.
    void clear() { *this = MediaPosition(); }

 private:
    qint64 shownMs(int durationS, qint64 bootMs) const;
    void   anchor(qint64 positionMs, qint64 ageMs, int durationS, qint64 bootMs);

    bool m_playing = false;
    // the position at m_anchorBootMs, age included
    qint64 m_anchorMs = 0;
    qint64 m_anchorBootMs = 0;

    // the values reported last, to recognise the same report received again
    std::optional<qint64> m_reportedMs;
    std::optional<qint64> m_reportedTimestampMs;
};

}  // namespace entity
}  // namespace ui
}  // namespace uc

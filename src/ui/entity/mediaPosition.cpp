// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "mediaPosition.h"

#include <time.h>

#include <QDateTime>
#include <QElapsedTimer>

namespace uc {
namespace ui {
namespace entity {

MediaPosition::TimestampStatus MediaPosition::parseTimestamp(const QVariant &value, qint64 *msecsSinceEpoch) {
    // a JSON null: the player has no position, which is not worth a log line
    if (value.isNull()) {
        return TimestampStatus::Missing;
    }

    QDateTime timestamp = QDateTime::fromString(value.toString(), Qt::ISODateWithMs);
    if (!timestamp.isValid()) {
        return TimestampStatus::Malformed;
    }

    // without a time zone in the text Qt reads local time, the Core-API means UTC
    if (timestamp.timeSpec() == Qt::LocalTime) {
        timestamp.setTimeSpec(Qt::UTC);
    }

    *msecsSinceEpoch = timestamp.toMSecsSinceEpoch();
    return TimestampStatus::Valid;
}

qint64 MediaPosition::bootClockMs() {
#ifdef CLOCK_BOOTTIME
    // QElapsedTimer is CLOCK_MONOTONIC on Linux, which stands still during suspend while the media plays on
    struct timespec now = {};
    clock_gettime(CLOCK_BOOTTIME, &now);
    return static_cast<qint64>(now.tv_sec) * 1000 + now.tv_nsec / 1000000;
#else
    static const QElapsedTimer timer = [] {
        QElapsedTimer started;
        started.start();
        return started;
    }();
    return timer.elapsed();
#endif
}

void MediaPosition::report(std::optional<qint64> positionMs, std::optional<qint64> timestampMs, int durationS,
                           qint64 bootMs, qint64 wallMs) {
    if (!positionMs && !timestampMs) {
        return;
    }

    if (!timestampMs) {
        // a position without a timestamp counts from its arrival, unless it is the one shown (as before timestamps)
        m_reportedMs = positionMs;
        m_reportedTimestampMs.reset();
        if (*positionMs / 1000 != shownSeconds(durationS, bootMs)) {
            anchor(*positionMs, 0, durationS, bootMs);
        }
        return;
    }

    if (positionMs) {
        // the same report again, e.g. the entity loaded again after a wakeup: the boot clock has counted on
        if (m_reportedMs == positionMs && m_reportedTimestampMs == timestampMs) {
            return;
        }
        m_reportedMs = positionMs;
    } else if (m_reportedTimestampMs == timestampMs) {
        return;
    }
    m_reportedTimestampMs = timestampMs;

    // a timestamp without a position applies to the position reported last, if there is one
    if (m_reportedMs) {
        anchor(*m_reportedMs, qMax<qint64>(0, wallMs - *timestampMs), durationS, bootMs);
    }
}

void MediaPosition::setPlaying(bool playing, int durationS, qint64 bootMs) {
    if (playing == m_playing) {
        return;
    }

    // continue from the shown position
    m_anchorMs = shownMs(durationS, bootMs);
    m_anchorBootMs = bootMs;
    m_playing = playing;
}

int MediaPosition::shownSeconds(int durationS, qint64 bootMs) const {
    return static_cast<int>(shownMs(durationS, bootMs) / 1000);
}

qint64 MediaPosition::shownMs(int durationS, qint64 bootMs) const {
    // without a duration (live content) the position does not advance
    if (!m_playing || durationS <= 0) {
        return m_anchorMs;
    }
    return qBound<qint64>(0, m_anchorMs + qMax<qint64>(0, bootMs - m_anchorBootMs), durationS * 1000LL);
}

void MediaPosition::anchor(qint64 positionMs, qint64 ageMs, int durationS, qint64 bootMs) {
    // the age counts only for a player that plays and advances: a paused player and live content without a duration
    // stand where the position was reported
    m_anchorMs = positionMs + (m_playing && durationS > 0 ? ageMs : 0);
    m_anchorBootMs = bootMs;
}

}  // namespace entity
}  // namespace ui
}  // namespace uc

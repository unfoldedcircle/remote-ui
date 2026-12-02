// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QChar>
#include <QString>
#include <QTime>

namespace uc {
namespace ui {

/**
 * @brief The two numbers of the home screen that are arithmetic rather than drawing: the height the
 * page header takes and the text the large clock shows. Free functions in a header so the unit tests
 * can reach them without a QQmlEngine (ADR 0009, ADR 0012).
 *
 * See openspec/specs/pages "Page header tap and activity bar" for the heights and
 * openspec/changes/casa-home-screen for the home page.
 */
namespace homeScreen {

/// The header without an activity bar.
constexpr int HEADER_PLAIN = 260;
/// The header with an activity bar whose current entry shows no media image.
constexpr int HEADER_WITH_ACTIVITY = 440;
/// The header with an activity bar whose current entry shows a media image, outside the home page.
constexpr int HEADER_WITH_MEDIA_IMAGE = 680;

/**
 * @brief The height of a page header.
 *
 * The home page never grows to HEADER_WITH_MEDIA_IMAGE: the clock has taken that height, so the card
 * keeps MediaComponent's own horizontal form instead of the 420 px artwork hero
 * (casa-home-screen, D5).
 */
inline int headerHeight(bool hasActivityBar, bool hasMediaImage, bool isHomePage) {
    if (!hasActivityBar) {
        return HEADER_PLAIN;
    }

    if (hasMediaImage && !isHomePage) {
        return HEADER_WITH_MEDIA_IMAGE;
    }

    return HEADER_WITH_ACTIVITY;
}

/**
 * @brief The text of the large clock: hours and minutes, never the meridiem.
 *
 * A clock that spells the meridiem cannot be larger than about 95 px inside the gutter, two thirds of
 * what the bare time allows, so the meridiem stays with the status bar's clock
 * (docs/design-system.md section 4). The 24-hour hour is zero padded, the 12-hour hour is not, and
 * midnight and noon read 12.
 *
 * Empty while the time is not known yet, so the header draws the picture alone and no placeholder
 * (ADR 0015).
 */
inline QString largeClockText(const QTime& time, bool clock24h) {
    if (!time.isValid()) {
        return QString();
    }

    const QString minute = QString("%1").arg(time.minute(), 2, 10, QChar('0'));

    if (clock24h) {
        return QString("%1:%2").arg(time.hour(), 2, 10, QChar('0')).arg(minute);
    }

    const int hour = time.hour() % 12 == 0 ? 12 : time.hour() % 12;
    return QString("%1:%2").arg(hour).arg(minute);
}

}  // namespace homeScreen
}  // namespace ui
}  // namespace uc

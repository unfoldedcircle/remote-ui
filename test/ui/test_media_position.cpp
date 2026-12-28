// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QJsonDocument>
#include <QtTest>

#include "ui/entity/mediaPosition.h"

using uc::ui::entity::MediaPosition;
using Status = MediaPosition::TimestampStatus;

/**
 * The media position a player shows, from the reported position, its timestamp and the playback state, see
 * src/ui/entity/mediaPosition.h. The clocks are passed in: no test sleeps or depends on the clocks of the machine.
 */
class testMediaPosition : public QObject {
    Q_OBJECT

 private slots:
    void parse_homeAssistantFormat();
    void parse_zulu();
    void parse_withoutZoneIsUtc();
    void parse_otherOffset();
    void parse_malformed_data();
    void parse_malformed();
    void parse_nullIsMissing();

    void playing_lateRefresh();
    void playing_standby();
    void playing_noDuration();
    void playing_endOfTheMedia();
    void paused_withoutPositionReport();
    void paused_oldPosition();
    void loaded_inTheMiddleOfATrack();
    void position_withoutTimestamp();
    void position_malformedTimestamp();
    void timestamp_inTheFuture();
    void age_beyondTheDuration();
    void wallClock_setWhilePlaying();

    void message_newPairIsAnchoredWithItsAge();
    void message_newPositionWithoutTimestampHasNoAge();
    void message_newTimestampAppliesToTheLastPosition();
    void message_timestampWithoutAnyPosition();
    void message_samePairLeavesTheCountAlone();
    void message_positionShownLeavesTheCountAlone();
    void message_empty();
    void clear_showsZeroAndForgetsTheReport();
};

// an arbitrary reading of the boot clock and the wall clock at the start of a test
static constexpr qint64 kBoot = 5000000;
static const qint64     kWall = QDateTime(QDate(2026, 12, 15), QTime(7, 30), Qt::UTC).toMSecsSinceEpoch();
static constexpr int    kSecond = 1000;
static constexpr int    kMinute = 60 * kSecond;
static constexpr int    kTenMinutes = 600;

static qint64 utcMs(int hour, int minute, int second, int ms) {
    return QDateTime(QDate(2026, 12, 15), QTime(hour, minute, second, ms), Qt::UTC).toMSecsSinceEpoch();
}

// Home Assistant sends six fraction digits and an offset
void testMediaPosition::parse_homeAssistantFormat() {
    qint64 ms = 0;
    QCOMPARE(MediaPosition::parseTimestamp(QStringLiteral("2026-12-15T07:30:00.123456+00:00"), &ms), Status::Valid);
    QCOMPARE(ms, utcMs(7, 30, 0, 123));
}

void testMediaPosition::parse_zulu() {
    qint64 ms = 0;
    QCOMPARE(MediaPosition::parseTimestamp(QStringLiteral("2026-12-15T07:30:00.5Z"), &ms), Status::Valid);
    QCOMPARE(ms, utcMs(7, 30, 0, 500));
    QCOMPARE(MediaPosition::parseTimestamp(QStringLiteral("2026-12-15T07:30:00Z"), &ms), Status::Valid);
    QCOMPARE(ms, utcMs(7, 30, 0, 0));
}

// without a zone the value is UTC, whatever the time zone of the remote
void testMediaPosition::parse_withoutZoneIsUtc() {
    const QByteArray previousTz = qgetenv("TZ");
    qputenv("TZ", "America/New_York");
    tzset();

    qint64       ms = 0;
    const Status status = MediaPosition::parseTimestamp(QStringLiteral("2026-12-15T07:30:00.250"), &ms);

    if (previousTz.isNull()) {
        qunsetenv("TZ");
    } else {
        qputenv("TZ", previousTz);
    }
    tzset();

    QCOMPARE(status, Status::Valid);
    QCOMPARE(ms, utcMs(7, 30, 0, 250));
}

void testMediaPosition::parse_otherOffset() {
    qint64 ms = 0;
    QCOMPARE(MediaPosition::parseTimestamp(QStringLiteral("2026-12-15T08:30:00.123456+01:00"), &ms), Status::Valid);
    QCOMPARE(ms, utcMs(7, 30, 0, 123));
}

void testMediaPosition::parse_malformed_data() {
    QTest::addColumn<QVariant>("value");

    QTest::newRow("word") << QVariant(QStringLiteral("yesterday"));
    QTest::newRow("empty") << QVariant(QStringLiteral(""));
    QTest::newRow("invalid date") << QVariant(QStringLiteral("2026-13-45T07:30:00Z"));
    QTest::newRow("number") << QVariant(1734247800);
}

void testMediaPosition::parse_malformed() {
    QFETCH(QVariant, value);

    qint64 ms = 42;
    QCOMPARE(MediaPosition::parseTimestamp(value, &ms), Status::Malformed);
    QCOMPARE(ms, 42);
}

// The core and Home Assistant send null for a player without a position: missing, not malformed
void testMediaPosition::parse_nullIsMissing() {
    qint64 ms = 42;
    QCOMPARE(MediaPosition::parseTimestamp(QVariant(), &ms), Status::Missing);

    // the way the Core-API client converts a JSON message
    const QVariantMap attributes =
        QJsonDocument::fromJson(R"({"media_position": null, "media_position_updated_at": null})").toVariant().toMap();
    QVERIFY(attributes.contains(QStringLiteral("media_position_updated_at")));
    QCOMPARE(MediaPosition::parseTimestamp(attributes.value(QStringLiteral("media_position_updated_at")), &ms),
             Status::Missing);
    QCOMPARE(ms, 42);
}

// a player at 1:00 plays and the UI is busy for 5 s: the next refresh shows 1:05
void testMediaPosition::playing_lateRefresh() {
    MediaPosition position;
    position.setPlaying(true, kTenMinutes, kBoot);
    position.report(60 * kSecond, kWall, kTenMinutes, kBoot, kWall);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot), 60);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 999), 60);

    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 5 * kSecond), 65);
}

// the remote sleeps for 2 minutes while a 10 minute track plays at 3:00, and the core reports the same position and
// timestamp again after the wakeup: 5:00
void testMediaPosition::playing_standby() {
    MediaPosition position;
    position.setPlaying(true, kTenMinutes, kBoot);
    position.report(180 * kSecond, kWall, kTenMinutes, kBoot, kWall);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot), 180);

    const qint64 wakeup = kBoot + 2 * kMinute;
    position.report(180 * kSecond, kWall, kTenMinutes, wakeup, kWall + 2 * kMinute);

    QCOMPARE(position.shownSeconds(kTenMinutes, wakeup), 300);
}

// live content without a duration: the position stays where it was reported
void testMediaPosition::playing_noDuration() {
    MediaPosition position;
    position.setPlaying(true, 0, kBoot);
    position.report(30 * kSecond, kWall - kMinute, 0, kBoot, kWall);

    QCOMPARE(position.shownSeconds(0, kBoot), 30);
    QCOMPARE(position.shownSeconds(0, kBoot + 10 * kMinute), 30);
}

void testMediaPosition::playing_endOfTheMedia() {
    MediaPosition position;
    position.setPlaying(true, 200, kBoot);
    position.report(198 * kSecond, std::nullopt, 200, kBoot, kWall);

    QCOMPARE(position.shownSeconds(200, kBoot + 1 * kSecond), 199);
    QCOMPARE(position.shownSeconds(200, kBoot + 2 * kSecond), 200);
    QCOMPARE(position.shownSeconds(200, kBoot + 5 * kMinute), 200);
}

// a player showing 2:10 is reported Paused without a new position and Playing again 30 s later: it shows 2:10 while
// paused and continues from 2:10
void testMediaPosition::paused_withoutPositionReport() {
    MediaPosition position;
    position.setPlaying(true, kTenMinutes, kBoot);
    position.report(125 * kSecond, kWall, kTenMinutes, kBoot, kWall);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 5 * kSecond), 130);

    position.setPlaying(false, kTenMinutes, kBoot + 5 * kSecond);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 5 * kSecond), 130);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 35 * kSecond), 130);

    position.setPlaying(true, kTenMinutes, kBoot + 35 * kSecond);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 35 * kSecond), 130);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 36 * kSecond), 131);
}

// a Paused player is loaded with position 90 and a timestamp of 10 minutes ago: 1:30
void testMediaPosition::paused_oldPosition() {
    MediaPosition position;
    position.report(90 * kSecond, kWall - 10 * kMinute, kTenMinutes, kBoot, kWall);

    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot), 90);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + kMinute), 90);
}

// a Playing player is loaded with position 0 and a timestamp of 2 minutes ago: 2:00, continuing from there
void testMediaPosition::loaded_inTheMiddleOfATrack() {
    MediaPosition position;
    position.setPlaying(true, kTenMinutes, kBoot);
    position.report(0, kWall - 2 * kMinute, kTenMinutes, kBoot, kWall);

    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot), 120);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 3 * kSecond), 123);
}

// a position without a timestamp is shown as reported and advances from its arrival
void testMediaPosition::position_withoutTimestamp() {
    MediaPosition position;
    position.setPlaying(true, kTenMinutes, kBoot);
    position.report(42 * kSecond, std::nullopt, kTenMinutes, kBoot, kWall);

    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot), 42);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 3 * kSecond), 45);
}

// a malformed timestamp is treated as missing: the position counts from its arrival
void testMediaPosition::position_malformedTimestamp() {
    qint64 timestamp = 0;
    QCOMPARE(MediaPosition::parseTimestamp(QStringLiteral("yesterday"), &timestamp), Status::Malformed);

    MediaPosition position;
    position.setPlaying(true, kTenMinutes, kBoot);
    position.report(42 * kSecond, std::nullopt, kTenMinutes, kBoot, kWall);

    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 3 * kSecond), 45);
}

// a timestamp 30 s ahead of the remote's clock: shown as reported, advancing from its arrival
void testMediaPosition::timestamp_inTheFuture() {
    MediaPosition position;
    position.setPlaying(true, kTenMinutes, kBoot);
    position.report(42 * kSecond, kWall + 30 * kSecond, kTenMinutes, kBoot, kWall);

    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot), 42);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 3 * kSecond), 45);
}

// duration 3 minutes, position 0 with a timestamp of 10 minutes ago: 3:00
void testMediaPosition::age_beyondTheDuration() {
    MediaPosition position;
    position.setPlaying(true, 180, kBoot);
    position.report(0, kWall - 10 * kMinute, 180, kBoot, kWall);

    QCOMPARE(position.shownSeconds(180, kBoot), 180);
}

// the remote's clock is set 5 minutes forward while a player shows 1:00: it continues from 1:00
void testMediaPosition::wallClock_setWhilePlaying() {
    MediaPosition position;
    position.setPlaying(true, kTenMinutes, kBoot);
    position.report(60 * kSecond, kWall, kTenMinutes, kBoot, kWall);

    // a report that only changes something else does not reach the position; the wall clock is read at arrival only
    position.report(std::nullopt, std::nullopt, kTenMinutes, kBoot + kSecond, kWall + 5 * kMinute);

    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + kSecond), 61);
}

// position or timestamp differ from the pair reported last, the timestamp is valid: the position with its age
void testMediaPosition::message_newPairIsAnchoredWithItsAge() {
    MediaPosition position;
    position.setPlaying(true, kTenMinutes, kBoot);
    position.report(10 * kSecond, kWall - 5 * kSecond, kTenMinutes, kBoot, kWall);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot), 15);

    // a new position with the same timestamp
    position.report(100 * kSecond, kWall - 5 * kSecond, kTenMinutes, kBoot + kSecond, kWall + kSecond);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + kSecond), 106);

    // the same position with a new timestamp
    position.report(100 * kSecond, kWall + kSecond, kTenMinutes, kBoot + kSecond, kWall + kSecond);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + kSecond), 100);
}

// a new position without a valid timestamp: the position with age 0
void testMediaPosition::message_newPositionWithoutTimestampHasNoAge() {
    MediaPosition position;
    position.setPlaying(true, kTenMinutes, kBoot);
    position.report(10 * kSecond, kWall - 5 * kSecond, kTenMinutes, kBoot, kWall);

    position.report(100 * kSecond, std::nullopt, kTenMinutes, kBoot + kSecond, kWall + kSecond);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + kSecond), 100);
}

// only a new valid timestamp: the position reported last, not the shown one, with the age of the new timestamp
void testMediaPosition::message_newTimestampAppliesToTheLastPosition() {
    MediaPosition position;
    position.setPlaying(true, kTenMinutes, kBoot);
    position.report(10 * kSecond, kWall, kTenMinutes, kBoot, kWall);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 20 * kSecond), 30);

    position.report(std::nullopt, kWall + 15 * kSecond, kTenMinutes, kBoot + 20 * kSecond, kWall + 20 * kSecond);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 20 * kSecond), 15);

    // the same timestamp again
    position.report(std::nullopt, kWall + 15 * kSecond, kTenMinutes, kBoot + 30 * kSecond, kWall + 30 * kSecond);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 30 * kSecond), 25);
}

// a timestamp before any position has nothing to apply to
void testMediaPosition::message_timestampWithoutAnyPosition() {
    MediaPosition position;
    position.setPlaying(true, kTenMinutes, kBoot);
    position.report(std::nullopt, kWall - kMinute, kTenMinutes, kBoot, kWall);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + kSecond), 1);

    // the position that follows is judged by its own timestamp
    position.report(0, kWall - kMinute, kTenMinutes, kBoot + kSecond, kWall + kSecond);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + kSecond), 61);
}

// position and timestamp both as reported last: the count goes on, also across a pause
void testMediaPosition::message_samePairLeavesTheCountAlone() {
    MediaPosition position;
    position.setPlaying(true, kTenMinutes, kBoot);
    position.report(10 * kSecond, kWall, kTenMinutes, kBoot, kWall);

    position.report(10 * kSecond, kWall, kTenMinutes, kBoot + 30 * kSecond, kWall + 30 * kSecond);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 30 * kSecond), 40);

    position.setPlaying(false, kTenMinutes, kBoot + 30 * kSecond);
    position.report(10 * kSecond, kWall, kTenMinutes, kBoot + 40 * kSecond, kWall + 40 * kSecond);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 40 * kSecond), 40);
}

// a position without any timestamp that is the one shown: the count goes on, as before timestamps
void testMediaPosition::message_positionShownLeavesTheCountAlone() {
    MediaPosition position;
    position.setPlaying(true, kTenMinutes, kBoot);
    position.report(10 * kSecond, std::nullopt, kTenMinutes, kBoot, kWall);

    // 12.9 s shown as 12: a report of 12.0 s does not set the count back by 0.9 s
    position.report(12 * kSecond, std::nullopt, kTenMinutes, kBoot + 2900, kWall + 2900);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 3000), 13);

    // the same position without a timestamp again, no longer the one shown: counts from its arrival
    position.report(12 * kSecond, std::nullopt, kTenMinutes, kBoot + 5 * kSecond, kWall + 5 * kSecond);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + 5 * kSecond), 12);
}

// a message without position and timestamp, e.g. a new title
void testMediaPosition::message_empty() {
    MediaPosition position;
    position.setPlaying(true, kTenMinutes, kBoot);
    position.report(10 * kSecond, kWall, kTenMinutes, kBoot, kWall);

    position.report(std::nullopt, std::nullopt, kTenMinutes, kBoot + kSecond, kWall + kSecond);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + kSecond), 11);
}

// the player turned off
void testMediaPosition::clear_showsZeroAndForgetsTheReport() {
    MediaPosition position;
    position.setPlaying(true, kTenMinutes, kBoot);
    position.report(10 * kSecond, kWall, kTenMinutes, kBoot, kWall);

    position.clear();
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + kMinute), 0);

    // the same report after the player is on again is a new one
    position.report(10 * kSecond, kWall, kTenMinutes, kBoot + kMinute, kWall + kMinute);
    QCOMPARE(position.shownSeconds(kTenMinutes, kBoot + kMinute), 10);
}

QTEST_GUILESS_MAIN(testMediaPosition)

#include "test_media_position.moc"

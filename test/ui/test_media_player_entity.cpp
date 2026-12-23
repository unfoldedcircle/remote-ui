// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QtTest>

#include "ui/entity/mediaPlayer.h"

/**
 * A physical button mapped to a command of a media player in an activity goes through
 * MediaPlayer::mappedButtonPressed / Repeated / Released.
 *
 * For a media player with the feature `press_and_hold`, a command without params and without a long-press mapping is
 * sent as a tap at the release, or with `press: true` while the button is held and `media_player.stop_send` at the
 * release, never as a single command followed by a hold: a device with another function for a held key would always
 * run the single-press function first.
 * Every other mapping keeps the behaviour it had: the command on the press and on every auto-repeat, nothing at the
 * release.
 */
class testUiMediaPlayer : public QObject {
    Q_OBJECT

 private slots:
    void withoutFeature_sendsCommandOnPressAndRepeat_data();
    void withoutFeature_sendsCommandOnPressAndRepeat();

    void tap_sendsCommandOnRelease_data();
    void tap_sendsCommandOnRelease();
    void hold_sendsOnlyPressAndStop_data();
    void hold_sendsOnlyPressAndStop();
    void otherCommand_sentAsConfigured_data();
    void otherCommand_sentAsConfigured();
    void longPressMapping_sendsCommandOnPress();
    void lostRelease_nextPressIsATap();
    void buttons_keepSeparateState();

    void screenButtonCommand_data();
    void screenButtonCommand();

    void touchTap_sendsNothing();
    void touchHold_sendsPressThenStop();
    void touchHold_withoutFeature_sendsNothing();
    void touchHold_ofAnotherCommand_sendsNothing_data();
    void touchHold_ofAnotherCommand_sendsNothing();
    void touchCancel_afterTheHoldStarted_sendsStop();
    void cancelTouch_endsTheHoldAndSuppressesTheTap();
    void touchHold_endsAtTheLimit();

 private:
    using Sent = QPair<QString, QVariantMap>;

    static constexpr int kTouchDelay = uc::ui::entity::MediaPlayer::kTouchHoldDelayMs;
    static constexpr int kTouchPeriod = uc::ui::entity::MediaPlayer::kTouchRepeatPeriodMs;
    // generous: the tests also run on loaded CI machines
    static constexpr int kTouchSlack = 1000;

    static uc::ui::entity::MediaPlayer* makePlayer(QObject* parent, bool pressAndHold) {
        return makePlayer(parent, pressAndHold, QStringList{QStringLiteral("dpad"), QStringLiteral("volume_up_down")});
    }

    static uc::ui::entity::MediaPlayer* makePlayer(QObject* parent, bool pressAndHold, QStringList features) {
        QVariantMap name;
        name.insert(QStringLiteral("en"), QStringLiteral("TV"));

        if (pressAndHold) {
            features.append(QStringLiteral("press_and_hold"));
        }

        return new uc::ui::entity::MediaPlayer(QStringLiteral("player-1"), name, QStringLiteral("en"), QString(),
                                               QString(), QString(), features, true, QVariantMap(), QVariantMap(),
                                               QStringLiteral("hass.main"), parent);
    }

    // the commands the entity handed over for sending since the last call, in order
    static QList<Sent> takeSent(QSignalSpy& spy) {
        QList<Sent> sent;
        for (const QList<QVariant>& args : spy) {
            if (args.at(0).toString() != QStringLiteral("player-1")) {
                sent.append(Sent(QStringLiteral("<wrong entity>"), QVariantMap()));
                continue;
            }
            sent.append(Sent(args.at(1).toString(), args.at(2).toMap()));
        }
        spy.clear();
        return sent;
    }

    static Sent pressOf(const QString& cmdId) {
        return Sent(cmdId, QVariantMap{{QStringLiteral("press"), true}});
    }

    static Sent stopSend(const QString& command) {
        return Sent(QStringLiteral("media_player.stop_send"), QVariantMap{{QStringLiteral("command"), command}});
    }

    static void holdCommands() {
        QTest::addColumn<QString>("cmdId");

        QTest::newRow("entity command") << QStringLiteral("media_player.cursor_up");
        QTest::newRow("volume") << QStringLiteral("media_player.volume_up");
        QTest::newRow("simple command") << QStringLiteral("EXIT");
    }
};

void testUiMediaPlayer::withoutFeature_sendsCommandOnPressAndRepeat_data() {
    QTest::addColumn<bool>("hasLongPress");

    QTest::newRow("short press only") << false;
    QTest::newRow("with a long-press mapping") << true;
}

void testUiMediaPlayer::withoutFeature_sendsCommandOnPressAndRepeat() {
    QFETCH(bool, hasLongPress);

    QObject       parent;
    auto          player = makePlayer(&parent, false);
    QSignalSpy    spy(player, &uc::ui::entity::Base::command);
    const QString button = QStringLiteral("DPAD_UP");
    const QString cmdId = QStringLiteral("media_player.cursor_up");
    const Sent    plain(cmdId, QVariantMap());

    player->mappedButtonPressed(button, cmdId, QVariantMap(), hasLongPress);
    QCOMPARE(takeSent(spy), QList<Sent>{plain});

    player->mappedButtonRepeated(button, cmdId, QVariantMap());
    QCOMPARE(takeSent(spy), QList<Sent>{plain});

    player->mappedButtonReleased(button, cmdId, QVariantMap(), hasLongPress);
    QCOMPARE(takeSent(spy), QList<Sent>());
}

void testUiMediaPlayer::tap_sendsCommandOnRelease_data() {
    holdCommands();
}

void testUiMediaPlayer::tap_sendsCommandOnRelease() {
    QFETCH(QString, cmdId);

    QObject    parent;
    auto       player = makePlayer(&parent, true);
    QSignalSpy spy(player, &uc::ui::entity::Base::command);

    player->mappedButtonPressed(QStringLiteral("DPAD_UP"), cmdId, QVariantMap(), false);
    QCOMPARE(takeSent(spy), QList<Sent>());

    player->mappedButtonReleased(QStringLiteral("DPAD_UP"), cmdId, QVariantMap(), false);
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(cmdId, QVariantMap())});
}

void testUiMediaPlayer::hold_sendsOnlyPressAndStop_data() {
    holdCommands();
}

void testUiMediaPlayer::hold_sendsOnlyPressAndStop() {
    QFETCH(QString, cmdId);

    QObject    parent;
    auto       player = makePlayer(&parent, true);
    QSignalSpy spy(player, &uc::ui::entity::Base::command);

    player->mappedButtonPressed(QStringLiteral("DPAD_UP"), cmdId, QVariantMap(), false);
    player->mappedButtonRepeated(QStringLiteral("DPAD_UP"), cmdId, QVariantMap());
    player->mappedButtonRepeated(QStringLiteral("DPAD_UP"), cmdId, QVariantMap());
    QCOMPARE(takeSent(spy), (QList<Sent>{pressOf(cmdId), pressOf(cmdId)}));

    player->mappedButtonReleased(QStringLiteral("DPAD_UP"), cmdId, QVariantMap(), false);
    QCOMPARE(takeSent(spy), QList<Sent>{stopSend(cmdId)});
}

void testUiMediaPlayer::otherCommand_sentAsConfigured_data() {
    QTest::addColumn<QString>("cmdId");
    QTest::addColumn<QVariantMap>("params");

    QTest::newRow("command with params")
        << QStringLiteral("media_player.volume") << QVariantMap{{QStringLiteral("volume"), 20}};
    QTest::newRow("on") << QStringLiteral("media_player.on") << QVariantMap();
    QTest::newRow("off") << QStringLiteral("media_player.off") << QVariantMap();
    QTest::newRow("toggle") << QStringLiteral("media_player.toggle") << QVariantMap();
}

void testUiMediaPlayer::otherCommand_sentAsConfigured() {
    QFETCH(QString, cmdId);
    QFETCH(QVariantMap, params);

    QObject       parent;
    auto          player = makePlayer(&parent, true);
    QSignalSpy    spy(player, &uc::ui::entity::Base::command);
    const QString button = QStringLiteral("POWER");
    const Sent    configured(cmdId, params);

    player->mappedButtonPressed(button, cmdId, params, false);
    QCOMPARE(takeSent(spy), QList<Sent>{configured});

    player->mappedButtonRepeated(button, cmdId, params);
    QCOMPARE(takeSent(spy), QList<Sent>{configured});

    player->mappedButtonReleased(button, cmdId, params, false);
    QCOMPARE(takeSent(spy), QList<Sent>());
}

void testUiMediaPlayer::longPressMapping_sendsCommandOnPress() {
    QObject       parent;
    auto          player = makePlayer(&parent, true);
    QSignalSpy    spy(player, &uc::ui::entity::Base::command);
    const QString cmdId = QStringLiteral("media_player.cursor_enter");

    // ButtonNavigation calls the press of a button with a long-press mapping at its release
    player->mappedButtonPressed(QStringLiteral("DPAD_MIDDLE"), cmdId, QVariantMap(), true);
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(cmdId, QVariantMap())});

    player->mappedButtonReleased(QStringLiteral("DPAD_MIDDLE"), cmdId, QVariantMap(), true);
    QCOMPARE(takeSent(spy), QList<Sent>());
}

void testUiMediaPlayer::lostRelease_nextPressIsATap() {
    QObject       parent;
    auto          player = makePlayer(&parent, true);
    QSignalSpy    spy(player, &uc::ui::entity::Base::command);
    const QString button = QStringLiteral("DPAD_UP");
    const QString cmdId = QStringLiteral("media_player.cursor_up");

    // a hold whose release never arrives, e.g. the screen was closed
    player->mappedButtonPressed(button, cmdId, QVariantMap(), false);
    player->mappedButtonRepeated(button, cmdId, QVariantMap());
    takeSent(spy);

    player->mappedButtonPressed(button, cmdId, QVariantMap(), false);
    player->mappedButtonReleased(button, cmdId, QVariantMap(), false);
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(cmdId, QVariantMap())});
}

void testUiMediaPlayer::buttons_keepSeparateState() {
    QObject       parent;
    auto          player = makePlayer(&parent, true);
    QSignalSpy    spy(player, &uc::ui::entity::Base::command);
    const QString up = QStringLiteral("media_player.cursor_up");
    const QString volume = QStringLiteral("media_player.volume_up");

    player->mappedButtonPressed(QStringLiteral("VOLUME_UP"), volume, QVariantMap(), false);
    player->mappedButtonRepeated(QStringLiteral("VOLUME_UP"), volume, QVariantMap());
    takeSent(spy);

    // a tap on another button while the first is held
    player->mappedButtonPressed(QStringLiteral("DPAD_UP"), up, QVariantMap(), false);
    player->mappedButtonReleased(QStringLiteral("DPAD_UP"), up, QVariantMap(), false);
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(up, QVariantMap())});

    player->mappedButtonReleased(QStringLiteral("VOLUME_UP"), volume, QVariantMap(), false);
    QCOMPARE(takeSent(spy), QList<Sent>{stopSend(volume)});
}

void testUiMediaPlayer::screenButtonCommand_data() {
    QTest::addColumn<QStringList>("features");
    QTest::addColumn<QString>("button");
    QTest::addColumn<QString>("command");

    const QStringList none;
    const QStringList all{QStringLiteral("home"),          QStringLiteral("menu"),         QStringLiteral("dpad"),
                          QStringLiteral("color_buttons"), QStringLiteral("fast_forward"), QStringLiteral("rewind"),
                          QStringLiteral("channel_switcher")};

    QTest::newRow("HOME") << all << QStringLiteral("HOME") << QStringLiteral("media_player.home");
    QTest::newRow("HOME without home") << none << QStringLiteral("HOME") << QString();
    QTest::newRow("BACK") << all << QStringLiteral("BACK") << QStringLiteral("media_player.back");
    QTest::newRow("BACK with menu only")
        << QStringList{QStringLiteral("menu")} << QStringLiteral("BACK") << QStringLiteral("media_player.back");
    QTest::newRow("BACK without home and menu") << none << QStringLiteral("BACK") << QString();
    QTest::newRow("RED") << all << QStringLiteral("RED") << QStringLiteral("media_player.function_red");
    QTest::newRow("BLUE without color buttons") << none << QStringLiteral("BLUE") << QString();
    QTest::newRow("DPAD_UP") << all << QStringLiteral("DPAD_UP") << QStringLiteral("media_player.cursor_up");
    QTest::newRow("DPAD_MIDDLE") << all << QStringLiteral("DPAD_MIDDLE") << QStringLiteral("media_player.cursor_enter");
    QTest::newRow("DPAD_LEFT without dpad") << none << QStringLiteral("DPAD_LEFT") << QString();
    QTest::newRow("CHANNEL_UP") << all << QStringLiteral("CHANNEL_UP") << QStringLiteral("media_player.channel_up");
    QTest::newRow("CHANNEL_DOWN without channel switcher") << none << QStringLiteral("CHANNEL_DOWN") << QString();
    QTest::newRow("NEXT is fast forward")
        << all << QStringLiteral("NEXT") << QStringLiteral("media_player.fast_forward");
    QTest::newRow("NEXT without fast forward") << none << QStringLiteral("NEXT") << QStringLiteral("media_player.next");
    QTest::newRow("PREV is rewind") << all << QStringLiteral("PREV") << QStringLiteral("media_player.rewind");
    QTest::newRow("PREV without rewind") << none << QStringLiteral("PREV") << QStringLiteral("media_player.previous");
    QTest::newRow("VOLUME_UP") << none << QStringLiteral("VOLUME_UP") << QStringLiteral("media_player.volume_up");
    QTest::newRow("VOLUME_DOWN") << none << QStringLiteral("VOLUME_DOWN") << QStringLiteral("media_player.volume_down");
    // single commands on the screen: never held
    QTest::newRow("MUTE") << all << QStringLiteral("MUTE") << QString();
    QTest::newRow("PLAY") << all << QStringLiteral("PLAY") << QString();
    QTest::newRow("POWER") << all << QStringLiteral("POWER") << QString();
}

void testUiMediaPlayer::screenButtonCommand() {
    QFETCH(QStringList, features);
    QFETCH(QString, button);
    QFETCH(QString, command);

    QObject parent;
    QCOMPARE(makePlayer(&parent, true, features)->screenButtonCommand(button), command);
}

void testUiMediaPlayer::touchTap_sendsNothing() {
    QObject    parent;
    auto       player = makePlayer(&parent, true);
    QSignalSpy spy(player, &uc::ui::entity::Base::command);

    // the page button sends the tap itself
    player->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("media_player.cursor_up"), QVariantMap());
    QCOMPARE(player->touchReleased(QStringLiteral("touch:0:1")), false);
    QTest::qWait(kTouchDelay + kTouchPeriod);
    QCOMPARE(takeSent(spy), QList<Sent>());
}

void testUiMediaPlayer::touchHold_sendsPressThenStop() {
    QObject       parent;
    auto          player = makePlayer(&parent, true);
    QSignalSpy    spy(player, &uc::ui::entity::Base::command);
    QSignalSpy    holds(player, &uc::ui::entity::MediaPlayer::touchHoldStarted);
    const QString cmdId = QStringLiteral("media_player.volume_up");

    QElapsedTimer elapsed;
    elapsed.start();
    player->touchPressed(QStringLiteral("touch:0:1"), cmdId, QVariantMap());
    QCOMPARE(spy.count(), 0);

    QVERIFY(holds.wait(kTouchDelay + kTouchSlack));
    // Qt timers may fire a few percent early
    QVERIFY(elapsed.elapsed() >= kTouchDelay * 9 / 10);
    QCOMPARE(holds.at(0).at(0).toString(), QStringLiteral("touch:0:1"));

    QTRY_VERIFY_WITH_TIMEOUT(spy.count() >= 3, kTouchPeriod * 2 + kTouchSlack);
    QCOMPARE(holds.count(), 1);

    QCOMPARE(player->touchReleased(QStringLiteral("touch:0:1")), true);
    const QList<Sent> sent = takeSent(spy);
    QVERIFY(sent.size() >= 4);
    for (int i = 0; i < sent.size() - 1; ++i) {
        QCOMPARE(sent.at(i), pressOf(cmdId));
    }
    QCOMPARE(sent.last(), stopSend(cmdId));

    // the timer has stopped with the release
    QTest::qWait(kTouchPeriod * 2);
    QCOMPARE(takeSent(spy), QList<Sent>());
}

void testUiMediaPlayer::touchHold_withoutFeature_sendsNothing() {
    QObject    parent;
    auto       player = makePlayer(&parent, false);
    QSignalSpy spy(player, &uc::ui::entity::Base::command);

    player->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("media_player.volume_up"), QVariantMap());
    QTest::qWait(kTouchDelay + kTouchPeriod * 2);
    QCOMPARE(takeSent(spy), QList<Sent>());
    QCOMPARE(player->touchReleased(QStringLiteral("touch:0:1")), false);
}

void testUiMediaPlayer::touchHold_ofAnotherCommand_sendsNothing_data() {
    otherCommand_sentAsConfigured_data();
}

void testUiMediaPlayer::touchHold_ofAnotherCommand_sendsNothing() {
    QFETCH(QString, cmdId);
    QFETCH(QVariantMap, params);

    QObject    parent;
    auto       player = makePlayer(&parent, true);
    QSignalSpy spy(player, &uc::ui::entity::Base::command);

    player->touchPressed(QStringLiteral("touch:0:1"), cmdId, params);
    QTest::qWait(kTouchDelay + kTouchPeriod * 2);
    QCOMPARE(takeSent(spy), QList<Sent>());
    QCOMPARE(player->touchReleased(QStringLiteral("touch:0:1")), false);
}

void testUiMediaPlayer::touchCancel_afterTheHoldStarted_sendsStop() {
    QObject       parent;
    auto          player = makePlayer(&parent, true);
    QSignalSpy    spy(player, &uc::ui::entity::Base::command);
    QSignalSpy    holds(player, &uc::ui::entity::MediaPlayer::touchHoldStarted);
    const QString cmdId = QStringLiteral("media_player.cursor_up");

    player->touchPressed(QStringLiteral("touch:0:1"), cmdId, QVariantMap());
    QVERIFY(holds.wait(kTouchDelay + kTouchSlack));

    // the button disappears, e.g. its page is rebuilt
    player->touchCanceled(QStringLiteral("touch:0:1"));
    QCOMPARE(takeSent(spy).last(), stopSend(cmdId));
    QTest::qWait(kTouchPeriod * 2);
    QCOMPARE(takeSent(spy), QList<Sent>());
}

void testUiMediaPlayer::cancelTouch_endsTheHoldAndSuppressesTheTap() {
    QObject       parent;
    auto          player = makePlayer(&parent, true);
    QSignalSpy    spy(player, &uc::ui::entity::Base::command);
    QSignalSpy    holds(player, &uc::ui::entity::MediaPlayer::touchHoldStarted);
    const QString cmdId = QStringLiteral("media_player.cursor_up");

    player->touchPressed(QStringLiteral("touch:0:1"), cmdId, QVariantMap());
    QVERIFY(holds.wait(kTouchDelay + kTouchSlack));

    // touch input gets blocked, e.g. low power: the button never sees its release
    player->cancelTouch();
    QCOMPARE(takeSent(spy).last(), stopSend(cmdId));
    QTest::qWait(kTouchPeriod * 2);
    QCOMPARE(takeSent(spy), QList<Sent>());

    // a release that arrives after all must not send a tap, and only once
    QCOMPARE(player->touchReleased(QStringLiteral("touch:0:1")), true);
    QCOMPARE(player->touchReleased(QStringLiteral("touch:0:1")), false);
}

void testUiMediaPlayer::touchHold_endsAtTheLimit() {
    QObject    parent;
    auto       player = makePlayer(&parent, true);
    QSignalSpy spy(player, &uc::ui::entity::Base::command);
    QSignalSpy holds(player, &uc::ui::entity::MediaPlayer::touchHoldStarted);
    player->setTouchHoldMaxMs(kTouchPeriod * 3);

    player->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("media_player.cursor_up"), QVariantMap());
    QVERIFY(holds.wait(kTouchDelay + kTouchSlack));

    // the release never arrives: the hold ends by itself with a stop
    QTRY_VERIFY_WITH_TIMEOUT(
        !spy.isEmpty() && spy.last().at(1).toString() == QStringLiteral("media_player.stop_send"),
        kTouchPeriod * 5 + kTouchSlack);
    takeSent(spy);
    QTest::qWait(kTouchPeriod * 3);
    QCOMPARE(takeSent(spy), QList<Sent>());

    // the late release must not send a tap
    QCOMPARE(player->touchReleased(QStringLiteral("touch:0:1")), true);
}

QTEST_MAIN(testUiMediaPlayer)

#include "test_media_player_entity.moc"

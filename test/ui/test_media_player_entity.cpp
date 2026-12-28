// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QtTest>

#include "commandRecorder.h"
#include "ui/entity/mediaPlayer.h"

/**
 * A physical button mapped to a command of a media player in an activity goes through
 * MediaPlayer::mappedButtonPressed / Repeated / Released.
 *
 * Nothing is sent at the press. A command is sent once at the release, or with `press: true` while the button is held
 * and `media_player.stop_send` at the release, never as a single command followed by a hold: a device with another
 * function for a held key would always run the single-press function first.
 * With the feature `press_and_hold` every command without params is held, except the power commands. Without it, a
 * command is held if a repeated press of it makes sense, whichever button it is mapped to.
 */
class testUiMediaPlayer : public QObject {
    Q_OBJECT

 private slots:
    void heldCommand_repeatsByItsName_data();
    void heldCommand_repeatsByItsName();
    void repeats_waitForTheAnswerWithoutTheFeature();

    void tap_sendsCommandOnRelease_data();
    void tap_sendsCommandOnRelease();
    void hold_sendsOnlyPressAndStop_data();
    void hold_sendsOnlyPressAndStop();
    void otherCommand_sentAsConfigured_data();
    void otherCommand_sentAsConfigured();
    void longPressMapping_sendsTheTapOnly();
    void lostRelease_nextPressSendsTheStop();
    void buttons_keepSeparateState();

    void screenButtonCommand_data();
    void screenButtonCommand();
    void activityBarCommand();

    void touchTap_sendsNothing();
    void touchHold_sendsPressThenStop_data();
    void touchHold_sendsPressThenStop();
    void touchHold_ofAnotherCommand_sendsNothing_data();
    void touchHold_ofAnotherCommand_sendsNothing();
    void touchCancel_afterTheHoldStarted_sendsStop();
    void cancelTouch_endsTheHoldAndSuppressesTheTap();
    void touchHold_endsAtTheLimit();

 private:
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
    static QList<Sent> takeSent(CommandRecorder& spy) { return spy.take(); }

    static Sent pressOf(const QString& cmdId) {
        return Sent(heldCmd(cmdId), QVariantMap{{QStringLiteral("press"), true}});
    }

    static Sent stopSend(const QString& command) {
        return Sent(heldCmd(QStringLiteral("media_player.stop_send")),
                    QVariantMap{{QStringLiteral("command"), command}});
    }

    static void holdCommands() {
        QTest::addColumn<QString>("cmdId");

        QTest::newRow("entity command") << QStringLiteral("media_player.cursor_up");
        QTest::newRow("volume") << QStringLiteral("media_player.volume_up");
        QTest::newRow("simple command") << QStringLiteral("EXIT");
    }
};

void testUiMediaPlayer::heldCommand_repeatsByItsName_data() {
    QTest::addColumn<QString>("cmdId");
    QTest::addColumn<bool>("withoutFeature");
    QTest::addColumn<bool>("withFeature");

    const auto add = [](const QStringList& commands, bool withoutFeature, bool withFeature) {
        for (const QString& command : commands) {
            QTest::newRow(qPrintable(command)) << command << withoutFeature << withFeature;
        }
    };
    const auto entityCommands = [](QStringList commands) {
        return commands.replaceInStrings(QRegularExpression(QStringLiteral("^")), QStringLiteral("media_player."));
    };

    add(entityCommands({"volume_up", "volume_down", "cursor_up", "cursor_down", "cursor_left", "cursor_right",
                        "channel_up", "channel_down", "fast_forward", "rewind"}),
        true, true);
    // every other command without params of the core's command list
    add(entityCommands({"play_pause",    "stop",
                        "next",          "previous",
                        "mute_toggle",   "mute",
                        "unmute",        "cursor_enter",
                        "digit_0",       "digit_1",
                        "digit_2",       "digit_3",
                        "digit_4",       "digit_5",
                        "digit_6",       "digit_7",
                        "digit_8",       "digit_9",
                        "function_red",  "function_green",
                        "function_blue", "function_yellow",
                        "home",          "menu",
                        "context_menu",  "guide",
                        "info",          "back",
                        "eject",         "open_close",
                        "audio_track",   "subtitle",
                        "record",        "my_recordings",
                        "live",          "settings",
                        "clear_playlist"}),
        false, true);
    // simple commands: the same names behave the same, any other name repeats
    add({"VOLUME_UP", "VOL_UP_FINE", "CURSOR_LEFT", "REWIND", "NETFLIX", "PLAYBACK_SPEED_UP", "HOMEPAGE_DOWN"}, true,
        true);
    add({"PLAY_PAUSE",  "PLAY",        "PAUSE",     "NEXT",      "HOME",
         "Back",        "EXIT",        "MUTE",      "VOL_MUTE",  "SUBTITLE_TOGGLE",
         "APP_NETFLIX", "INPUT_HDMI1", "MODE_GAME", "HOME_LONG", "DIGIT_5",
         "DIGIT_10+",   "OK",          "Enter",     "SELECT",    "RED",
         "GREEN",       "YELLOW",      "BLUE"},
        false, true);
    // power is a single command for every entity
    add(entityCommands({"on", "off", "toggle"}), false, false);
    add({"POWER", "KEY_POWER", "PowerOn", "POWER_LONG", "OFF"}, false, false);
}

void testUiMediaPlayer::heldCommand_repeatsByItsName() {
    QFETCH(QString, cmdId);

    for (bool pressAndHold : {false, true}) {
        QFETCH(bool, withoutFeature);
        QFETCH(bool, withFeature);
        const bool repeats = pressAndHold ? withFeature : withoutFeature;

        QObject         parent;
        auto            player = makePlayer(&parent, pressAndHold);
        CommandRecorder spy(player);

        // the button doesn't matter
        for (const QString& button : {QStringLiteral("VOLUME_UP"), QStringLiteral("RED")}) {
            player->mappedButtonPressed(button, cmdId, QVariantMap(), false);
            QCOMPARE(takeSent(spy), QList<Sent>());
            player->mappedButtonRepeated(button);
            player->mappedButtonReleased(button);
            QCOMPARE(takeSent(spy), repeats ? (QList<Sent>{pressOf(cmdId), stopSend(cmdId)})
                                            : QList<Sent>{Sent(cmdId, QVariantMap())});
        }
        // a touch holds the same commands
        QCOMPARE(player->repeatingCommand(cmdId, QVariantMap()), repeats ? cmdId : QString());
    }

    // whatever the command, the POWER button never repeats
    QObject         parent;
    auto            player = makePlayer(&parent, true);
    CommandRecorder spy(player);
    player->mappedButtonPressed(QStringLiteral("POWER"), cmdId, QVariantMap(), false);
    player->mappedButtonRepeated(QStringLiteral("POWER"));
    player->mappedButtonReleased(QStringLiteral("POWER"));
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(cmdId, QVariantMap())});
}

void testUiMediaPlayer::repeats_waitForTheAnswerWithoutTheFeature() {
    for (bool pressAndHold : {false, true}) {
        QObject    parent;
        auto       player = makePlayer(&parent, pressAndHold);
        QSignalSpy held(player, &uc::ui::entity::MediaPlayer::heldCommand);

        player->mappedButtonPressed(QStringLiteral("VOLUME_UP"), QStringLiteral("media_player.volume_up"),
                                    QVariantMap(), false);
        player->mappedButtonRepeated(QStringLiteral("VOLUME_UP"));
        player->mappedButtonReleased(QStringLiteral("VOLUME_UP"));

        QCOMPARE(held.count(), 2);
        QCOMPARE(held.at(0).at(3).toBool(), !pressAndHold);
        // the stop is always sent
        QCOMPARE(held.at(1).at(3).toBool(), false);
    }
}

void testUiMediaPlayer::tap_sendsCommandOnRelease_data() {
    holdCommands();
}

void testUiMediaPlayer::tap_sendsCommandOnRelease() {
    QFETCH(QString, cmdId);

    QObject    parent;
    auto       player = makePlayer(&parent, true);
    CommandRecorder spy(player);

    player->mappedButtonPressed(QStringLiteral("DPAD_UP"), cmdId, QVariantMap(), false);
    QCOMPARE(takeSent(spy), QList<Sent>());

    player->mappedButtonReleased(QStringLiteral("DPAD_UP"));
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(cmdId, QVariantMap())});
}

void testUiMediaPlayer::hold_sendsOnlyPressAndStop_data() {
    holdCommands();
}

void testUiMediaPlayer::hold_sendsOnlyPressAndStop() {
    QFETCH(QString, cmdId);

    QObject    parent;
    auto       player = makePlayer(&parent, true);
    CommandRecorder spy(player);

    player->mappedButtonPressed(QStringLiteral("DPAD_UP"), cmdId, QVariantMap(), false);
    player->mappedButtonRepeated(QStringLiteral("DPAD_UP"));
    player->mappedButtonRepeated(QStringLiteral("DPAD_UP"));
    QCOMPARE(takeSent(spy), (QList<Sent>{pressOf(cmdId), pressOf(cmdId)}));

    player->mappedButtonReleased(QStringLiteral("DPAD_UP"));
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

    QObject         parent;
    auto            player = makePlayer(&parent, true);
    CommandRecorder spy(player);
    const Sent      configured(cmdId, params);

    // once, at the release
    for (const QString& button : {QStringLiteral("RED"), QStringLiteral("VOLUME_UP")}) {
        player->mappedButtonPressed(button, cmdId, params, false);
        player->mappedButtonRepeated(button);
        QCOMPARE(takeSent(spy), QList<Sent>());
        player->mappedButtonReleased(button);
        QCOMPARE(takeSent(spy), QList<Sent>{configured});
    }
}

void testUiMediaPlayer::longPressMapping_sendsTheTapOnly() {
    QObject       parent;
    auto          player = makePlayer(&parent, true);
    CommandRecorder spy(player);
    const QString cmdId = QStringLiteral("media_player.cursor_enter");

    // ButtonNavigation calls the press of a button with a long-press mapping at its release
    player->mappedButtonPressed(QStringLiteral("DPAD_MIDDLE"), cmdId, QVariantMap(), true);
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(cmdId, QVariantMap())});

    player->mappedButtonReleased(QStringLiteral("DPAD_MIDDLE"));
    QCOMPARE(takeSent(spy), QList<Sent>());
}

void testUiMediaPlayer::lostRelease_nextPressSendsTheStop() {
    QObject       parent;
    auto          player = makePlayer(&parent, true);
    CommandRecorder spy(player);
    const QString button = QStringLiteral("DPAD_UP");
    const QString cmdId = QStringLiteral("media_player.cursor_up");

    // a hold whose release never arrives, e.g. the screen was closed
    player->mappedButtonPressed(button, cmdId, QVariantMap(), false);
    player->mappedButtonRepeated(button);
    takeSent(spy);

    player->mappedButtonPressed(button, cmdId, QVariantMap(), false);
    player->mappedButtonReleased(button);
    QCOMPARE(takeSent(spy), (QList<Sent>{stopSend(cmdId), Sent(cmdId, QVariantMap())}));
}

void testUiMediaPlayer::buttons_keepSeparateState() {
    QObject       parent;
    auto          player = makePlayer(&parent, true);
    CommandRecorder spy(player);
    const QString up = QStringLiteral("media_player.cursor_up");
    const QString volume = QStringLiteral("media_player.volume_up");

    player->mappedButtonPressed(QStringLiteral("VOLUME_UP"), volume, QVariantMap(), false);
    player->mappedButtonRepeated(QStringLiteral("VOLUME_UP"));
    takeSent(spy);

    // a tap on another button while the first is held
    player->mappedButtonPressed(QStringLiteral("DPAD_UP"), up, QVariantMap(), false);
    player->mappedButtonReleased(QStringLiteral("DPAD_UP"));
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(up, QVariantMap())});

    player->mappedButtonReleased(QStringLiteral("VOLUME_UP"));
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
    QTest::newRow("MUTE") << none << QStringLiteral("MUTE") << QStringLiteral("media_player.mute_toggle");
    QTest::newRow("PLAY") << none << QStringLiteral("PLAY") << QStringLiteral("media_player.play_pause");
    QTest::newRow("POWER while on") << QStringList{QStringLiteral("on_off")} << QStringLiteral("POWER")
                                    << QStringLiteral("media_player.off");
    QTest::newRow("POWER without on_off") << none << QStringLiteral("POWER") << QString();
    QTest::newRow("STOP") << all << QStringLiteral("STOP") << QString();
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
    CommandRecorder spy(player);

    // the page button sends the tap itself
    player->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("media_player.cursor_up"), QVariantMap());
    QCOMPARE(player->touchReleased(QStringLiteral("touch:0:1")), false);
    QTest::qWait(kTouchDelay + kTouchPeriod);
    QCOMPARE(takeSent(spy), QList<Sent>());
}

void testUiMediaPlayer::touchHold_sendsPressThenStop_data() {
    QTest::addColumn<bool>("pressAndHold");

    QTest::newRow("with press_and_hold") << true;
    QTest::newRow("without press_and_hold") << false;
}

void testUiMediaPlayer::touchHold_sendsPressThenStop() {
    QFETCH(bool, pressAndHold);

    QObject       parent;
    auto            player = makePlayer(&parent, pressAndHold);
    CommandRecorder spy(player);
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

void testUiMediaPlayer::touchHold_ofAnotherCommand_sendsNothing_data() {
    otherCommand_sentAsConfigured_data();
    QTest::newRow("power command by its name") << QStringLiteral("POWER_TOGGLE") << QVariantMap();
}

void testUiMediaPlayer::touchHold_ofAnotherCommand_sendsNothing() {
    QFETCH(QString, cmdId);
    QFETCH(QVariantMap, params);

    QObject    parent;
    auto       player = makePlayer(&parent, true);
    CommandRecorder spy(player);

    player->touchPressed(QStringLiteral("touch:0:1"), cmdId, params);
    QTest::qWait(kTouchDelay + kTouchPeriod * 2);
    QCOMPARE(takeSent(spy), QList<Sent>());
    QCOMPARE(player->touchReleased(QStringLiteral("touch:0:1")), false);
}

void testUiMediaPlayer::touchCancel_afterTheHoldStarted_sendsStop() {
    QObject       parent;
    auto          player = makePlayer(&parent, true);
    CommandRecorder spy(player);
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
    CommandRecorder spy(player);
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
    CommandRecorder spy(player);
    QSignalSpy holds(player, &uc::ui::entity::MediaPlayer::touchHoldStarted);
    player->setTouchHoldMaxMs(kTouchPeriod * 3);

    player->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("media_player.cursor_up"), QVariantMap());
    QVERIFY(holds.wait(kTouchDelay + kTouchSlack));

    // the release never arrives: the hold ends by itself with a stop
    QTRY_VERIFY_WITH_TIMEOUT(!spy.isEmpty() && spy.last().first == heldCmd(QStringLiteral("media_player.stop_send")),
                             kTouchPeriod * 5 + kTouchSlack);
    takeSent(spy);
    QTest::qWait(kTouchPeriod * 3);
    QCOMPARE(takeSent(spy), QList<Sent>());

    // the late release must not send a tap
    QCOMPARE(player->touchReleased(QStringLiteral("touch:0:1")), true);
}

void testUiMediaPlayer::activityBarCommand() {
    QObject parent;
    // the bar's NEXT and PREV skip, also with the fast-forward and rewind features the screen uses
    auto player = makePlayer(&parent, true, QStringList{QStringLiteral("fast_forward"), QStringLiteral("rewind")});

    QCOMPARE(player->activityBarCommand(QStringLiteral("VOLUME_UP")), QStringLiteral("media_player.volume_up"));
    QCOMPARE(player->activityBarCommand(QStringLiteral("VOLUME_DOWN")), QStringLiteral("media_player.volume_down"));
    QCOMPARE(player->activityBarCommand(QStringLiteral("MUTE")), QStringLiteral("media_player.mute_toggle"));
    QCOMPARE(player->activityBarCommand(QStringLiteral("PLAY")), QStringLiteral("media_player.play_pause"));
    QCOMPARE(player->activityBarCommand(QStringLiteral("NEXT")), QStringLiteral("media_player.next"));
    QCOMPARE(player->activityBarCommand(QStringLiteral("PREV")), QStringLiteral("media_player.previous"));
    QCOMPARE(player->activityBarCommand(QStringLiteral("DPAD_UP")), QString());
}

QTEST_MAIN(testUiMediaPlayer)

#include "test_media_player_entity.moc"

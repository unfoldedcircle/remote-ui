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

 private:
    using Sent = QPair<QString, QVariantMap>;

    static uc::ui::entity::MediaPlayer* makePlayer(QObject* parent, bool pressAndHold) {
        QVariantMap name;
        name.insert(QStringLiteral("en"), QStringLiteral("TV"));

        QStringList features{QStringLiteral("dpad"), QStringLiteral("volume_up_down")};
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

QTEST_MAIN(testUiMediaPlayer)

#include "test_media_player_entity.moc"

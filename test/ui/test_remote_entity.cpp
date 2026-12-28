// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QtTest>

#include "commandRecorder.h"
#include "ui/entity/remote.h"

/**
 * A physical button mapped to a command of a remote, on the remote's screen or in an activity, goes through
 * Remote::mappedButtonPressed / Repeated / Released.
 *
 * A simple command of an IR remote without a long-press mapping is sent as a tap at the release, or as a continuous
 * IR repeat while the button is held, never as a single command followed by a hold: devices that use another function
 * for a held key (skip on a press, search while held) would always run the single-press function first.
 * The same holds for a remote with the feature `press_and_hold`, a driver's remote that takes a held button, also for a
 * `remote.send` or `remote.send_cmd` whose only param is `command`.
 * Every other remote gets the same tap at the release, and the same repeats and `remote.stop_send` for a command that
 * repeats. A command that toggles, opens or selects something is sent once, at the release.
 */
class testUiRemote : public QObject {
    Q_OBJECT

 private slots:
    void isIrRemote_data();
    void isIrRemote();
    void irTap_sendsCommandOnRelease();
    void irHold_sendsOnlyRepeatsAndStop();
    void irLongPressMapping_sendsTheTapOnly();
    void irEntityCommand_sentAsConfigured();
    void otherRemote_sendsCommandOnRelease_data();
    void otherRemote_sendsCommandOnRelease();
    void otherRemote_entityCommandSentAsConfigured();
    void irLostRelease_nextPressSendsTheStop();
    void irButtons_keepSeparateState();
    void irSingleEntityCommand_sentAsConfigured();

    void pressAndHoldTap_sendsCommandOnRelease();
    void pressAndHoldHold_sendsOnlyRepeatsAndStop();
    void pressAndHoldSingleEntityCommand_data();
    void pressAndHoldSingleEntityCommand();
    void pressAndHoldOtherEntityCommand_sentAsConfigured_data();
    void pressAndHoldOtherEntityCommand_sentAsConfigured();
    void pressAndHoldLongPressMapping_sendsTheTapOnly();
    void pressAndHoldLostRelease_nextPressSendsTheStop();
    void bluetoothWithStopSendFeature_isNotIr();

    void singleCommandOnARepeatingButton_isHeldByItsCommand_data();
    void singleCommandOnARepeatingButton_isHeldByItsCommand();
    void configuredRepeatOnARepeatingButton_isAnOrdinaryCommand();
    void power_isAlwaysATap_data();
    void power_isAlwaysATap();
    void endHeldButtons_sendsTheStopOfAHoldOnly();
    void pageButtonTapped_data();
    void pageButtonTapped();

    void touchTap_sendsNothing();
    void touchHold_sendsRepeatsThenStop_data();
    void touchHold_sendsRepeatsThenStop();
    void touchHold_singleCommandOfAnEntityCommand_repeatsAsSimpleCommand();
    void touchHold_releasedRightAtTheStart_endsWithStop();
    void touchHold_repeatsAtThePeriod();
    void touchHold_endsAtTheLimit();
    void cancelTouch_endsTheHoldAndSuppressesTheTap();
    void cancelTouch_beforeTheHold_sendsNothing();
    void touchHold_entityDestroyed_stops();
    void touchCancel_beforeTheHold_sendsNothing();
    void touchCancel_afterTheHoldStarted_sendsStop();
    void touchOnAnotherButton_endsTheFirst();
    void touchRelease_ofAnotherButton_isIgnored();
    void touchExcludedCommand_neverStartsAHold();
    void repeatingCommand_data();
    void repeatingCommand();
    void bluetoothKeys_onlySomeRepeat_data();
    void bluetoothKeys_onlySomeRepeat();

 private:
    static uc::ui::entity::Remote* makeRemote(QObject* parent, const QString& integrationId,
                                              QStringList features = QStringList()) {
        // the core gives its IR remotes the feature `send`, every other remote has `send_cmd`
        if (features.isEmpty()) {
            features.append(integrationId == QStringLiteral("uc.main") ? QStringLiteral("send")
                                                                       : QStringLiteral("send_cmd"));
        }

        QVariantMap name;
        name.insert(QStringLiteral("en"), QStringLiteral("Player"));

        return new uc::ui::entity::Remote(QStringLiteral("remote-1"), name, QStringLiteral("en"), QString(), QString(),
                                          QString(), features, true, QVariantMap(),
                                          QVariantMap(), integrationId, parent);
    }

    // the commands the entity handed over for sending since the last call, in order
    static QList<Sent> takeSent(CommandRecorder& spy) { return spy.take(); }

    // the repeat of an IR remote, or of another remote with sendCmd `remote.send_cmd`
    static Sent repeatOf(const QString& command, const QString& sendCmd = QStringLiteral("remote.send")) {
        QVariantMap params;
        params.insert(QStringLiteral("command"), command);
        params.insert(QStringLiteral("repeat"), 4);
        params.insert(QStringLiteral("press"), true);
        return Sent(heldCmd(sendCmd), params);
    }

    static Sent cmdRepeatOf(const QString& command) { return repeatOf(command, QStringLiteral("remote.send_cmd")); }

    static Sent stopSend(const QString& command) {
        return Sent(heldCmd(QStringLiteral("remote.stop_send")), QVariantMap{{QStringLiteral("command"), command}});
    }

    static QVariantMap someParams() { return QVariantMap{{QStringLiteral("repeat"), 2}}; }
};

void testUiRemote::isIrRemote_data() {
    QTest::addColumn<QString>("integrationId");
    QTest::addColumn<bool>("ir");

    QTest::newRow("IR remote") << QStringLiteral("uc.main") << true;
    QTest::newRow("Bluetooth remote") << QStringLiteral("uc_bt.main") << false;
    QTest::newRow("integration remote") << QStringLiteral("hass.main") << false;
    QTest::newRow("no integration") << QString() << false;
}

void testUiRemote::isIrRemote() {
    QFETCH(QString, integrationId);
    QFETCH(bool, ir);

    QObject parent;
    QCOMPARE(makeRemote(&parent, integrationId)->isIrRemote(), ir);
}

void testUiRemote::irTap_sendsCommandOnRelease() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);

    remote->mappedButtonPressed(QStringLiteral("NEXT"), QStringLiteral("NEXT"), someParams(), false);
    QCOMPARE(takeSent(spy), QList<Sent>());

    remote->mappedButtonReleased(QStringLiteral("NEXT"));
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(QStringLiteral("NEXT"), someParams())});
}

void testUiRemote::irHold_sendsOnlyRepeatsAndStop() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);

    remote->mappedButtonPressed(QStringLiteral("NEXT"), QStringLiteral("NEXT"), QVariantMap(), false);
    QCOMPARE(takeSent(spy), QList<Sent>());

    remote->mappedButtonRepeated(QStringLiteral("NEXT"));
    remote->mappedButtonRepeated(QStringLiteral("NEXT"));
    QCOMPARE(takeSent(spy),
             (QList<Sent>{repeatOf(QStringLiteral("NEXT")), repeatOf(QStringLiteral("NEXT"))}));

    remote->mappedButtonReleased(QStringLiteral("NEXT"));
    QCOMPARE(takeSent(spy), QList<Sent>{stopSend(QStringLiteral("NEXT"))});
}

void testUiRemote::irLongPressMapping_sendsTheTapOnly() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);

    // ButtonNavigation calls the press at the release of a button with a long press, then the release
    remote->mappedButtonPressed(QStringLiteral("NEXT"), QStringLiteral("NEXT"), QVariantMap(), true);
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(QStringLiteral("NEXT"), QVariantMap())});

    remote->mappedButtonReleased(QStringLiteral("NEXT"));
    QCOMPARE(takeSent(spy), QList<Sent>());
}

void testUiRemote::irEntityCommand_sentAsConfigured() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);

    const QString     cmd = QStringLiteral("remote.send_sequence");
    const QVariantMap params{{QStringLiteral("sequence"), QStringLiteral("1,2")}};

    remote->mappedButtonPressed(QStringLiteral("DIGIT_1"), cmd, params, false);
    remote->mappedButtonRepeated(QStringLiteral("DIGIT_1"));
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(cmd, params)});

    remote->mappedButtonReleased(QStringLiteral("DIGIT_1"));
    QCOMPARE(takeSent(spy), QList<Sent>());
}

void testUiRemote::otherRemote_sendsCommandOnRelease_data() {
    QTest::addColumn<QString>("integrationId");

    QTest::newRow("integration remote without press_and_hold") << QStringLiteral("hass.main");
    QTest::newRow("Bluetooth remote") << QStringLiteral("uc_bt.main");
}

void testUiRemote::otherRemote_sendsCommandOnRelease() {
    QFETCH(QString, integrationId);

    QObject         parent;
    auto            remote = makeRemote(&parent, integrationId);
    CommandRecorder spy(remote);
    const QString   volume = QStringLiteral("VOLUME_UP");

    // a tap: no stop
    remote->mappedButtonPressed(volume, volume, someParams(), false);
    QCOMPARE(takeSent(spy), QList<Sent>());
    remote->mappedButtonReleased(volume);
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(volume, someParams())});

    // a hold: the same repeats and the same stop as with press_and_hold, whichever button it is
    for (const QString& button : {volume, QStringLiteral("RED")}) {
        remote->mappedButtonPressed(button, volume, someParams(), false);
        remote->mappedButtonRepeated(button);
        remote->mappedButtonReleased(button);
        QCOMPARE(takeSent(spy), (QList<Sent>{cmdRepeatOf(volume), stopSend(volume)}));
    }

    // a command that doesn't repeat: once per press, also on a volume button
    for (const QString& button : {volume, QStringLiteral("DPAD_MIDDLE")}) {
        remote->mappedButtonPressed(button, QStringLiteral("CURSOR_ENTER"), QVariantMap(), false);
        remote->mappedButtonRepeated(button);
        QCOMPARE(takeSent(spy), QList<Sent>());
        remote->mappedButtonReleased(button);
        QCOMPARE(takeSent(spy), QList<Sent>{Sent(QStringLiteral("CURSOR_ENTER"), QVariantMap())});
    }
}

void testUiRemote::otherRemote_entityCommandSentAsConfigured() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("hass.main"));
    CommandRecorder spy(remote);

    const QString     cmd = QStringLiteral("remote.send_cmd");
    const QVariantMap params{{QStringLiteral("command"), QStringLiteral("MENU")}};

    remote->mappedButtonPressed(QStringLiteral("MENU"), cmd, params, false);
    remote->mappedButtonRepeated(QStringLiteral("MENU"));
    QCOMPARE(takeSent(spy), QList<Sent>());
    remote->mappedButtonReleased(QStringLiteral("MENU"));
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(cmd, params)});
}

void testUiRemote::irLostRelease_nextPressSendsTheStop() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);

    // a hold whose release never arrives
    remote->mappedButtonPressed(QStringLiteral("NEXT"), QStringLiteral("NEXT"), QVariantMap(), false);
    remote->mappedButtonRepeated(QStringLiteral("NEXT"));
    takeSent(spy);

    remote->mappedButtonPressed(QStringLiteral("NEXT"), QStringLiteral("NEXT"), QVariantMap(), false);
    remote->mappedButtonReleased(QStringLiteral("NEXT"));
    QCOMPARE(takeSent(spy),
             (QList<Sent>{stopSend(QStringLiteral("NEXT")), Sent(QStringLiteral("NEXT"), QVariantMap())}));
}

void testUiRemote::irButtons_keepSeparateState() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);

    // NEXT held, then PREV tapped before NEXT is released
    remote->mappedButtonPressed(QStringLiteral("NEXT"), QStringLiteral("NEXT"), QVariantMap(), false);
    remote->mappedButtonRepeated(QStringLiteral("NEXT"));
    remote->mappedButtonPressed(QStringLiteral("PREV"), QStringLiteral("PREVIOUS"), QVariantMap(), false);
    remote->mappedButtonReleased(QStringLiteral("PREV"));
    remote->mappedButtonReleased(QStringLiteral("NEXT"));

    QCOMPARE(takeSent(spy),
             (QList<Sent>{repeatOf(QStringLiteral("NEXT")), Sent(QStringLiteral("PREVIOUS"), QVariantMap()),
                          stopSend(QStringLiteral("NEXT"))}));
}

void testUiRemote::irSingleEntityCommand_sentAsConfigured() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);

    const QString     cmd = QStringLiteral("remote.send");
    const QVariantMap params{{QStringLiteral("command"), QStringLiteral("MENU")}};

    remote->mappedButtonPressed(QStringLiteral("MENU"), cmd, params, false);
    remote->mappedButtonRepeated(QStringLiteral("MENU"));
    remote->mappedButtonReleased(QStringLiteral("MENU"));
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(cmd, params)});
}

static QStringList pressAndHoldFeatures() {
    return QStringList{QStringLiteral("send_cmd"), QStringLiteral("press_and_hold")};
}

void testUiRemote::pressAndHoldTap_sendsCommandOnRelease() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("androidtv.main"), pressAndHoldFeatures());
    CommandRecorder spy(remote);

    remote->mappedButtonPressed(QStringLiteral("DPAD_MIDDLE"), QStringLiteral("OK"), someParams(), false);
    QCOMPARE(takeSent(spy), QList<Sent>());

    remote->mappedButtonReleased(QStringLiteral("DPAD_MIDDLE"));
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(QStringLiteral("OK"), someParams())});
}

void testUiRemote::pressAndHoldHold_sendsOnlyRepeatsAndStop() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("androidtv.main"), pressAndHoldFeatures());
    CommandRecorder spy(remote);

    remote->mappedButtonPressed(QStringLiteral("DPAD_MIDDLE"), QStringLiteral("OK"), QVariantMap(), false);
    QCOMPARE(takeSent(spy), QList<Sent>());

    remote->mappedButtonRepeated(QStringLiteral("DPAD_MIDDLE"));
    remote->mappedButtonRepeated(QStringLiteral("DPAD_MIDDLE"));
    QCOMPARE(takeSent(spy), (QList<Sent>{cmdRepeatOf(QStringLiteral("OK")), cmdRepeatOf(QStringLiteral("OK"))}));

    remote->mappedButtonReleased(QStringLiteral("DPAD_MIDDLE"));
    QCOMPARE(takeSent(spy), QList<Sent>{stopSend(QStringLiteral("OK"))});
}

void testUiRemote::pressAndHoldSingleEntityCommand_data() {
    QTest::addColumn<QString>("cmd");

    QTest::newRow("remote.send_cmd") << QStringLiteral("remote.send_cmd");
    QTest::newRow("remote.send") << QStringLiteral("remote.send");
}

void testUiRemote::pressAndHoldSingleEntityCommand() {
    QFETCH(QString, cmd);

    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("androidtv.main"), pressAndHoldFeatures());
    CommandRecorder spy(remote);

    const QVariantMap params{{QStringLiteral("command"), QStringLiteral("MENU")}};

    // a tap: the command as configured, at the release
    remote->mappedButtonPressed(QStringLiteral("MENU"), cmd, params, false);
    QCOMPARE(takeSent(spy), QList<Sent>());
    remote->mappedButtonReleased(QStringLiteral("MENU"));
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(cmd, params)});

    // a hold: like the simple command it sends
    remote->mappedButtonPressed(QStringLiteral("MENU"), cmd, params, false);
    remote->mappedButtonRepeated(QStringLiteral("MENU"));
    remote->mappedButtonReleased(QStringLiteral("MENU"));
    QCOMPARE(takeSent(spy), (QList<Sent>{cmdRepeatOf(QStringLiteral("MENU")), stopSend(QStringLiteral("MENU"))}));
}

void testUiRemote::pressAndHoldOtherEntityCommand_sentAsConfigured_data() {
    QTest::addColumn<QString>("cmd");
    QTest::addColumn<QVariantMap>("params");

    QTest::newRow("command with its own params")
        << QStringLiteral("remote.send_cmd")
        << QVariantMap{{QStringLiteral("command"), QStringLiteral("MENU")}, {QStringLiteral("repeat"), 2}};
    QTest::newRow("sequence") << QStringLiteral("remote.send_cmd_sequence")
                              << QVariantMap{{QStringLiteral("sequence"), QStringLiteral("UP,DOWN")}};
    QTest::newRow("empty command") << QStringLiteral("remote.send_cmd")
                                   << QVariantMap{{QStringLiteral("command"), QStringLiteral(" ")}};
    QTest::newRow("toggle") << QStringLiteral("remote.toggle") << QVariantMap();
}

void testUiRemote::pressAndHoldOtherEntityCommand_sentAsConfigured() {
    QFETCH(QString, cmd);
    QFETCH(QVariantMap, params);

    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("androidtv.main"), pressAndHoldFeatures());
    CommandRecorder spy(remote);

    remote->mappedButtonPressed(QStringLiteral("MENU"), cmd, params, false);
    remote->mappedButtonRepeated(QStringLiteral("MENU"));
    remote->mappedButtonReleased(QStringLiteral("MENU"));
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(cmd, params)});
}

void testUiRemote::pressAndHoldLongPressMapping_sendsTheTapOnly() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("androidtv.main"), pressAndHoldFeatures());
    CommandRecorder spy(remote);

    // ButtonNavigation calls the press at the release of a button with a long press, then the release
    remote->mappedButtonPressed(QStringLiteral("DPAD_MIDDLE"), QStringLiteral("OK"), QVariantMap(), true);
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(QStringLiteral("OK"), QVariantMap())});

    remote->mappedButtonReleased(QStringLiteral("DPAD_MIDDLE"));
    QCOMPARE(takeSent(spy), QList<Sent>());
}

void testUiRemote::pressAndHoldLostRelease_nextPressSendsTheStop() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("androidtv.main"), pressAndHoldFeatures());
    CommandRecorder spy(remote);

    // a hold whose release never arrives
    remote->mappedButtonPressed(QStringLiteral("DPAD_MIDDLE"), QStringLiteral("OK"), QVariantMap(), false);
    remote->mappedButtonRepeated(QStringLiteral("DPAD_MIDDLE"));
    takeSent(spy);

    remote->mappedButtonPressed(QStringLiteral("DPAD_MIDDLE"), QStringLiteral("OK"), QVariantMap(), false);
    remote->mappedButtonReleased(QStringLiteral("DPAD_MIDDLE"));
    QCOMPARE(takeSent(spy), (QList<Sent>{stopSend(QStringLiteral("OK")), Sent(QStringLiteral("OK"), QVariantMap())}));
}

void testUiRemote::bluetoothWithStopSendFeature_isNotIr() {
    // the core gives a Bluetooth remote `send_cmd` and `send_key`; a feature the UI doesn't know is ignored
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc_bt.main"),
                                   QStringList{QStringLiteral("send_cmd"), QStringLiteral("send_key")});
    CommandRecorder spy(remote);

    remote->mappedButtonPressed(QStringLiteral("DPAD_MIDDLE"), QStringLiteral("HOME"), QVariantMap(), false);
    remote->mappedButtonRepeated(QStringLiteral("DPAD_MIDDLE"));
    remote->mappedButtonReleased(QStringLiteral("DPAD_MIDDLE"));
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(QStringLiteral("HOME"), QVariantMap())});
}

// A touch hold is driven by the entity's own timer: these tests wait real time, measured in the timing constants.
static constexpr int kTouchDelay = uc::ui::entity::Remote::kTouchHoldDelayMs;
static constexpr int kTouchPeriod = uc::ui::entity::Remote::kTouchRepeatPeriodMs;
// generous: the timers of a loaded CI machine fire late, never early by more than the timer precision
static constexpr int kTouchSlack = 1000;

void testUiRemote::touchTap_sendsNothing() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);
    QSignalSpy holds(remote, &uc::ui::entity::Remote::touchHoldStarted);

    remote->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("NEXT"), QVariantMap());
    // the button sends its tap itself
    QCOMPARE(remote->touchReleased(QStringLiteral("touch:0:1")), false);

    QTest::qWait(kTouchDelay + kTouchPeriod);
    QCOMPARE(takeSent(spy), QList<Sent>());
    QCOMPARE(holds.count(), 0);
}

void testUiRemote::touchHold_sendsRepeatsThenStop_data() {
    QTest::addColumn<QString>("integrationId");

    QTest::newRow("IR remote") << QStringLiteral("uc.main");
    QTest::newRow("integration remote") << QStringLiteral("hass.main");
    QTest::newRow("Bluetooth remote") << QStringLiteral("uc_bt.main");
}

void testUiRemote::touchHold_sendsRepeatsThenStop() {
    QFETCH(QString, integrationId);

    QObject    parent;
    auto       remote = makeRemote(&parent, integrationId);
    CommandRecorder spy(remote);
    QSignalSpy holds(remote, &uc::ui::entity::Remote::touchHoldStarted);

    QElapsedTimer elapsed;
    elapsed.start();
    remote->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("VOLUME_UP"), QVariantMap());
    QCOMPARE(spy.count(), 0);

    QVERIFY(holds.wait(kTouchDelay + kTouchSlack));
    // Qt timers may fire a few percent early
    QVERIFY(elapsed.elapsed() >= kTouchDelay * 9 / 10);
    QCOMPARE(holds.count(), 1);
    QCOMPARE(holds.at(0).at(0).toString(), QStringLiteral("touch:0:1"));

    QTRY_VERIFY_WITH_TIMEOUT(spy.count() >= 3, kTouchPeriod * 2 + kTouchSlack);
    QCOMPARE(holds.count(), 1);

    QCOMPARE(remote->touchReleased(QStringLiteral("touch:0:1")), true);
    const QList<Sent> sent = takeSent(spy);
    QVERIFY(sent.size() >= 4);
    for (int i = 0; i < sent.size() - 1; ++i) {
        QCOMPARE(sent.at(i), integrationId == QStringLiteral("uc.main") ? repeatOf(QStringLiteral("VOLUME_UP"))
                                                                        : cmdRepeatOf(QStringLiteral("VOLUME_UP")));
    }
    QCOMPARE(sent.last(), stopSend(QStringLiteral("VOLUME_UP")));

    // the timer has stopped with the release
    QTest::qWait(kTouchPeriod * 2);
    QCOMPARE(takeSent(spy), QList<Sent>());
}

void testUiRemote::touchHold_singleCommandOfAnEntityCommand_repeatsAsSimpleCommand() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("hass.main"));
    CommandRecorder spy(remote);
    QSignalSpy holds(remote, &uc::ui::entity::Remote::touchHoldStarted);

    const QVariantMap params{{QStringLiteral("command"), QStringLiteral("CURSOR_UP")}};
    remote->touchPressed(QStringLiteral("touch:1:0"), QStringLiteral("remote.send_cmd"), params);
    QVERIFY(holds.wait(kTouchDelay + kTouchSlack));
    QCOMPARE(remote->touchReleased(QStringLiteral("touch:1:0")), true);

    QCOMPARE(takeSent(spy),
             (QList<Sent>{cmdRepeatOf(QStringLiteral("CURSOR_UP")), stopSend(QStringLiteral("CURSOR_UP"))}));
    QTest::qWait(kTouchPeriod * 2);
    QCOMPARE(takeSent(spy), QList<Sent>());
}

void testUiRemote::touchHold_releasedRightAtTheStart_endsWithStop() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);

    // the finger is lifted in the handler of the hold start, before the first repeat
    connect(remote, &uc::ui::entity::Remote::touchHoldStarted, remote,
            [remote](const QString& touchId) { remote->touchReleased(touchId); });

    remote->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("NEXT"), QVariantMap());
    QTRY_VERIFY_WITH_TIMEOUT(spy.count() >= 2, kTouchDelay + kTouchSlack);
    QTest::qWait(kTouchPeriod * 2);
    // the first repeat, then the stop: no further repeat and no tap
    QCOMPARE(takeSent(spy), (QList<Sent>{repeatOf(QStringLiteral("NEXT")), stopSend(QStringLiteral("NEXT"))}));
}

void testUiRemote::touchHold_repeatsAtThePeriod() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);

    QList<qint64> at;
    QElapsedTimer clock;
    clock.start();
    connect(remote, &uc::ui::entity::Remote::heldCommand, remote, [&at, &clock]() { at.append(clock.elapsed()); });

    remote->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("NEXT"), QVariantMap());
    QTRY_VERIFY_WITH_TIMEOUT(at.size() >= 4, kTouchDelay + kTouchPeriod * 3 + kTouchSlack);
    remote->touchReleased(QStringLiteral("touch:0:1"));

    // a late timer stretches one gap, but none is much shorter than the period, and the average is close to it
    for (int i = 1; i < 4; ++i) {
        QVERIFY2(at.at(i) - at.at(i - 1) >= kTouchPeriod * 9 / 10,
                 qPrintable(QString::number(at.at(i) - at.at(i - 1))));
    }
    QVERIFY((at.at(3) - at.at(0)) / 3 < kTouchPeriod * 2);
}

void testUiRemote::touchHold_endsAtTheLimit() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);
    QSignalSpy holds(remote, &uc::ui::entity::Remote::touchHoldStarted);
    QVERIFY(uc::ui::entity::Remote::kTouchHoldMaxMs > kTouchDelay);
    remote->setTouchHoldMaxMs(kTouchPeriod * 3);

    remote->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("VOLUME_UP"), QVariantMap());
    QVERIFY(holds.wait(kTouchDelay + kTouchSlack));

    // the release never arrives: the hold ends by itself with a stop
    QTRY_VERIFY_WITH_TIMEOUT(!spy.isEmpty() && spy.last().first == heldCmd(QStringLiteral("remote.stop_send")),
                             kTouchPeriod * 5 + kTouchSlack);
    takeSent(spy);
    QTest::qWait(kTouchPeriod * 3);
    QCOMPARE(takeSent(spy), QList<Sent>());

    // the late release must not send a tap
    QCOMPARE(remote->touchReleased(QStringLiteral("touch:0:1")), true);
}

void testUiRemote::cancelTouch_endsTheHoldAndSuppressesTheTap() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);
    QSignalSpy holds(remote, &uc::ui::entity::Remote::touchHoldStarted);

    remote->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("VOLUME_UP"), QVariantMap());
    QVERIFY(holds.wait(kTouchDelay + kTouchSlack));

    // touch input gets blocked, e.g. low power: the button never sees its release
    remote->cancelTouch();
    QCOMPARE(takeSent(spy).last(), stopSend(QStringLiteral("VOLUME_UP")));
    QTest::qWait(kTouchPeriod * 2);
    QCOMPARE(takeSent(spy), QList<Sent>());

    // a release that arrives after all must not send a tap, and only once
    QCOMPARE(remote->touchReleased(QStringLiteral("touch:0:1")), true);
    QCOMPARE(remote->touchReleased(QStringLiteral("touch:0:1")), false);

    // a new touch starts from the beginning
    remote->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("VOLUME_UP"), QVariantMap());
    QCOMPARE(remote->touchReleased(QStringLiteral("touch:0:1")), false);
}

void testUiRemote::cancelTouch_beforeTheHold_sendsNothing() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);

    remote->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("VOLUME_UP"), QVariantMap());
    remote->cancelTouch();
    QTest::qWait(kTouchDelay + kTouchPeriod);
    QCOMPARE(takeSent(spy), QList<Sent>());
    // no hold: the release still sends its tap
    QCOMPARE(remote->touchReleased(QStringLiteral("touch:0:1")), false);
}

void testUiRemote::touchHold_entityDestroyed_stops() {
    auto       parent = new QObject();
    auto       remote = makeRemote(parent, QStringLiteral("uc.main"));
    QSignalSpy holds(remote, &uc::ui::entity::Remote::touchHoldStarted);

    remote->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("VOLUME_UP"), QVariantMap());
    QVERIFY(holds.wait(kTouchDelay + kTouchSlack));

    // the timer goes with the entity: nothing fires afterwards, and nothing crashes
    QSignalSpy destroyed(remote, &QObject::destroyed);
    delete parent;
    QCOMPARE(destroyed.count(), 1);
    QTest::qWait(kTouchPeriod * 3);
}

void testUiRemote::touchCancel_beforeTheHold_sendsNothing() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);
    QSignalSpy holds(remote, &uc::ui::entity::Remote::touchHoldStarted);

    remote->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("NEXT"), QVariantMap());
    remote->touchCanceled(QStringLiteral("touch:0:1"));

    QTest::qWait(kTouchDelay + kTouchPeriod * 2);
    QCOMPARE(takeSent(spy), QList<Sent>());
    QCOMPARE(holds.count(), 0);
}

void testUiRemote::touchCancel_afterTheHoldStarted_sendsStop() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);
    QSignalSpy holds(remote, &uc::ui::entity::Remote::touchHoldStarted);

    remote->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("NEXT"), QVariantMap());
    QVERIFY(holds.wait(kTouchDelay + kTouchSlack));
    remote->touchCanceled(QStringLiteral("touch:0:1"));

    const QList<Sent> sent = takeSent(spy);
    QVERIFY(sent.size() >= 2);
    QCOMPARE(sent.first(), repeatOf(QStringLiteral("NEXT")));
    QCOMPARE(sent.last(), stopSend(QStringLiteral("NEXT")));
    QVERIFY(!sent.contains(Sent(QStringLiteral("NEXT"), QVariantMap())));

    QTest::qWait(kTouchPeriod * 2);
    QCOMPARE(takeSent(spy), QList<Sent>());
}

void testUiRemote::touchOnAnotherButton_endsTheFirst() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);
    QSignalSpy holds(remote, &uc::ui::entity::Remote::touchHoldStarted);

    remote->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("NEXT"), QVariantMap());
    QVERIFY(holds.wait(kTouchDelay + kTouchSlack));
    takeSent(spy);

    // a second button: the first hold ends, the second touch starts from the beginning
    remote->touchPressed(QStringLiteral("touch:0:2"), QStringLiteral("PREVIOUS"), QVariantMap());
    QCOMPARE(takeSent(spy), QList<Sent>{stopSend(QStringLiteral("NEXT"))});
    QCOMPARE(remote->touchReleased(QStringLiteral("touch:0:1")), false);

    QCOMPARE(remote->touchReleased(QStringLiteral("touch:0:2")), false);
    QTest::qWait(kTouchDelay + kTouchPeriod);
    QCOMPARE(takeSent(spy), QList<Sent>());
}

void testUiRemote::touchRelease_ofAnotherButton_isIgnored() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);
    QSignalSpy holds(remote, &uc::ui::entity::Remote::touchHoldStarted);

    remote->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("NEXT"), QVariantMap());
    QCOMPARE(remote->touchReleased(QStringLiteral("touch:9:9")), false);
    remote->touchCanceled(QStringLiteral("touch:9:9"));

    // the touch still runs and becomes a hold
    QVERIFY(holds.wait(kTouchDelay + kTouchSlack));
    QCOMPARE(remote->touchReleased(QStringLiteral("touch:0:1")), true);
    QCOMPARE(takeSent(spy).last(), stopSend(QStringLiteral("NEXT")));
}

void testUiRemote::touchExcludedCommand_neverStartsAHold() {
    QObject    parent;
    auto       remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);
    QSignalSpy holds(remote, &uc::ui::entity::Remote::touchHoldStarted);

    remote->touchPressed(QStringLiteral("touch:0:1"), QStringLiteral("POWER_TOGGLE"), QVariantMap());
    QTest::qWait(kTouchDelay + kTouchPeriod * 2);
    QCOMPARE(holds.count(), 0);
    QCOMPARE(takeSent(spy), QList<Sent>());
    // the button sends its single tap
    QCOMPARE(remote->touchReleased(QStringLiteral("touch:0:1")), false);
}

void testUiRemote::repeatingCommand_data() {
    QTest::addColumn<QString>("cmdId");
    QTest::addColumn<QVariantMap>("params");
    QTest::addColumn<QString>("holdCommand");

    const QVariantMap none;
    const auto        command = [](const char* name) {
        return QVariantMap{{QStringLiteral("command"), QString::fromLatin1(name)}};
    };
    QVariantMap withRepeat = command("NEXT");
    withRepeat.insert(QStringLiteral("repeat"), 2);

    QTest::newRow("simple command") << QStringLiteral("VOLUME_UP") << none << QStringLiteral("VOLUME_UP");
    QTest::newRow("remote.send") << QStringLiteral("remote.send") << command("REWIND") << QStringLiteral("REWIND");
    QTest::newRow("remote.send_cmd") << QStringLiteral("remote.send_cmd") << command("CURSOR_UP")
                                     << QStringLiteral("CURSOR_UP");

    // a repeat would be one more press of the menu key
    QTest::newRow("remote.send_cmd MENU") << QStringLiteral("remote.send_cmd") << command("MENU") << QString();

    // any other command only taps
    QTest::newRow("remote.send with its own repeat") << QStringLiteral("remote.send") << withRepeat << QString();
    QTest::newRow("remote.send_cmd without command") << QStringLiteral("remote.send_cmd") << none << QString();
    QTest::newRow("remote.send with an empty command") << QStringLiteral("remote.send") << command("") << QString();
    QTest::newRow("other entity command") << QStringLiteral("remote.send_key") << none << QString();
    QTest::newRow("remote.send_sequence") << QStringLiteral("remote.send_sequence") << none << QString();
    QTest::newRow("remote.send_cmd_sequence") << QStringLiteral("remote.send_cmd_sequence") << none << QString();
    QTest::newRow("remote.on") << QStringLiteral("remote.on") << none << QString();
    QTest::newRow("remote.off") << QStringLiteral("remote.off") << none << QString();
    QTest::newRow("remote.toggle") << QStringLiteral("remote.toggle") << none << QString();

    // power commands
    QTest::newRow("POWER_TOGGLE") << QStringLiteral("POWER_TOGGLE") << none << QString();
    QTest::newRow("POWER_ON") << QStringLiteral("POWER_ON") << none << QString();
    QTest::newRow("POWER_OFF") << QStringLiteral("POWER_OFF") << none << QString();
    QTest::newRow("power in a name, mixed case") << QStringLiteral("PowerOn") << none << QString();
    QTest::newRow("KEY_POWER") << QStringLiteral("KEY_POWER") << none << QString();
    QTest::newRow("on") << QStringLiteral("on") << none << QString();
    QTest::newRow("OFF") << QStringLiteral("OFF") << none << QString();
    QTest::newRow("toggle") << QStringLiteral("toggle") << none << QString();
    QTest::newRow("remote.send POWER") << QStringLiteral("remote.send") << command("POWER") << QString();
    QTest::newRow("remote.send_cmd KEY_POWER")
        << QStringLiteral("remote.send_cmd") << command("KEY_POWER") << QString();
    QTest::newRow("remote.send TOGGLE") << QStringLiteral("remote.send") << command("TOGGLE") << QString();
}

void testUiRemote::repeatingCommand() {
    QFETCH(QString, cmdId);
    QFETCH(QVariantMap, params);
    QFETCH(QString, holdCommand);

    QObject parent;
    QCOMPARE(makeRemote(&parent, QStringLiteral("hass.main"))->repeatingCommand(cmdId, params), holdCommand);
}

void testUiRemote::bluetoothKeys_onlySomeRepeat_data() {
    QTest::addColumn<QString>("integrationId");
    QTest::addColumn<QString>("command");
    QTest::addColumn<bool>("repeats");

    const auto add = [](const char* integrationId, const QStringList& commands, bool repeats) {
        for (const QString& command : commands) {
            QTest::addRow("%s %s", integrationId, qPrintable(command))
                << QString::fromLatin1(integrationId) << command << repeats;
        }
    };
    add("uc_bt.main",
        {"CONSUMER_VOLUME_INCREMENT",
         "CONSUMER_VOLUME_DECREMENT",
         "KEY_VOLUME_UP",
         "KEY_VOLUME_DOWN",
         "KEY_MEDIA_VOLUME_UP",
         "KEY_MEDIA_VOLUME_DOWN",
         "KEY_UP_ARROW",
         "KEY_DOWN_ARROW",
         "KEY_LEFT_ARROW",
         "KEY_RIGHT_ARROW",
         "CONSUMER_MENU_UP",
         "CONSUMER_MENU_DOWN",
         "CONSUMER_MENU_LEFT",
         "CONSUMER_MENU_RIGHT",
         "CONSUMER_CHANNEL_INCREMENT",
         "CONSUMER_CHANNEL_DECREMENT",
         "KEY_PAGE_UP",
         "KEY_PAGE_DOWN",
         "CONSUMER_FAST_FORWARD",
         "CONSUMER_REWIND",
         "KEY_BACKSPACE"},
        true);
    // the keys of enter, play, next, stop, home, back, menu, the colour buttons and digits, and any other one
    add("uc_bt.main",
        {"KEY_RETURN",
         "KEYPAD_ENTER",
         "CONSUMER_MENU_PICK",
         "CONSUMER_PLAY_PAUSE",
         "CONSUMER_PLAY",
         "CONSUMER_SCAN_NEXT_TRACK",
         "CONSUMER_SCAN_PREVIOUS_TRACK",
         "CONSUMER_STOP",
         "CONSUMER_RECORD",
         "CONSUMER_AC_HOME",
         "CONSUMER_AC_BACK",
         "KEY_ESC",
         "KEY_LEFT_GUI",
         "CONSUMER_MENU",
         "CONSUMER_MUTE",
         "CONSUMER_RED_MENU_BUTTON",
         "KEY_5",
         "KEYPAD_5",
         "KEY_A",
         "SYSTEM_SLEEP",
         "CONSUMER_POWER"},
        false);
    // a name that is no Bluetooth key: the rule of every other remote
    add("uc_bt.main", {"VOLUME_UP", "VOL+"}, true);
    add("uc_bt.main", {"HOME", "PLAY_PAUSE"}, false);
    // an integration may use the same prefixes for names of its own
    add("hass.main", {"KEY_VOLUP", "KEY_UP", "KEY_FF", "KEY_RETURN"}, true);
}

void testUiRemote::bluetoothKeys_onlySomeRepeat() {
    QFETCH(QString, integrationId);
    QFETCH(QString, command);
    QFETCH(bool, repeats);

    QObject         parent;
    auto            remote = makeRemote(&parent, integrationId);
    CommandRecorder spy(remote);
    const QString   button = QStringLiteral("DPAD_MIDDLE");

    remote->mappedButtonPressed(button, command, QVariantMap(), false);
    remote->mappedButtonRepeated(button);
    remote->mappedButtonReleased(button);
    QCOMPARE(takeSent(spy), repeats ? (QList<Sent>{cmdRepeatOf(command), stopSend(command)})
                                    : QList<Sent>{Sent(command, QVariantMap())});
    // the same for a touch and for a single `remote.send_cmd`
    QCOMPARE(
        remote->repeatingCommand(QStringLiteral("remote.send_cmd"), QVariantMap{{QStringLiteral("command"), command}}),
        repeats ? command : QString());
}

void testUiRemote::singleCommandOnARepeatingButton_isHeldByItsCommand_data() {
    QTest::addColumn<QString>("integrationId");
    QTest::addColumn<QString>("sendCmd");

    QTest::newRow("IR remote") << QStringLiteral("uc.main") << QStringLiteral("remote.send");
    QTest::newRow("integration remote") << QStringLiteral("hass.main") << QStringLiteral("remote.send_cmd");
}

void testUiRemote::singleCommandOnARepeatingButton_isHeldByItsCommand() {
    QFETCH(QString, integrationId);
    QFETCH(QString, sendCmd);

    QObject           parent;
    auto              remote = makeRemote(&parent, integrationId);
    CommandRecorder   spy(remote);
    const QString     button = QStringLiteral("VOLUME_UP");
    const QVariantMap params{{QStringLiteral("command"), QStringLiteral("VOL+")}};

    remote->mappedButtonPressed(button, sendCmd, params, false);
    remote->mappedButtonRepeated(button);
    remote->mappedButtonReleased(button);
    QList<Sent> expected{repeatOf(QStringLiteral("VOL+"), sendCmd), stopSend(QStringLiteral("VOL+"))};
    if (integrationId == QStringLiteral("uc.main")) {
        // an IR remote gets an entity command at the press
        expected.prepend(Sent(sendCmd, params));
    }
    QCOMPARE(takeSent(spy), expected);
}

void testUiRemote::configuredRepeatOnARepeatingButton_isAnOrdinaryCommand() {
    QObject           parent;
    auto              remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder   spy(remote);
    const QString     button = QStringLiteral("VOLUME_UP");
    const QString     cmd = QStringLiteral("remote.send");
    const QVariantMap params{{QStringLiteral("command"), QStringLiteral("VOL+")}, {QStringLiteral("repeat"), 10}};

    remote->mappedButtonPressed(button, cmd, params, false);
    remote->mappedButtonRepeated(button);
    remote->mappedButtonReleased(button);
    QCOMPARE(takeSent(spy), (QList<Sent>{Sent(cmd, params), Sent(cmd, params)}));
}

void testUiRemote::power_isAlwaysATap_data() {
    QTest::addColumn<QString>("button");
    QTest::addColumn<QString>("cmdId");
    QTest::addColumn<QVariantMap>("params");

    const QVariantMap none;
    QTest::newRow("POWER button") << QStringLiteral("POWER") << QStringLiteral("STANDBY") << none;
    QTest::newRow("power command on RED") << QStringLiteral("RED") << QStringLiteral("POWER_TOGGLE") << none;
    QTest::newRow("power command on a repeating button")
        << QStringLiteral("VOLUME_UP") << QStringLiteral("POWER_TOGGLE") << none;
    QTest::newRow("remote.toggle") << QStringLiteral("VOLUME_UP") << QStringLiteral("remote.toggle") << none;
    QTest::newRow("single command") << QStringLiteral("RED") << QStringLiteral("remote.send")
                                    << QVariantMap{{QStringLiteral("command"), QStringLiteral("KEY_POWER")}};
}

void testUiRemote::power_isAlwaysATap() {
    QFETCH(QString, button);
    QFETCH(QString, cmdId);
    QFETCH(QVariantMap, params);

    for (const QString& integrationId : {QStringLiteral("uc.main"), QStringLiteral("hass.main")}) {
        QObject           parent;
        auto              remote = makeRemote(&parent, integrationId);
        CommandRecorder   spy(remote);
        const QList<Sent> once{Sent(cmdId, params)};
        remote->mappedButtonPressed(button, cmdId, params, false);
        remote->mappedButtonRepeated(button);
        QCOMPARE(takeSent(spy), QList<Sent>());
        remote->mappedButtonReleased(button);
        QCOMPARE(takeSent(spy), once);
    }
}

void testUiRemote::endHeldButtons_sendsTheStopOfAHoldOnly() {
    QObject         parent;
    auto            remote = makeRemote(&parent, QStringLiteral("uc.main"));
    CommandRecorder spy(remote);

    // NEXT is held, PREV is down and waits for its release
    remote->mappedButtonPressed(QStringLiteral("NEXT"), QStringLiteral("NEXT"), QVariantMap(), false);
    remote->mappedButtonRepeated(QStringLiteral("NEXT"));
    remote->mappedButtonPressed(QStringLiteral("PREV"), QStringLiteral("PREVIOUS"), QVariantMap(), false);
    takeSent(spy);

    remote->endHeldButtons();
    QCOMPARE(takeSent(spy), QList<Sent>{stopSend(QStringLiteral("NEXT"))});

    // whatever arrives later sends nothing
    remote->mappedButtonRepeated(QStringLiteral("NEXT"));
    remote->mappedButtonReleased(QStringLiteral("NEXT"));
    remote->mappedButtonReleased(QStringLiteral("PREV"));
    QCOMPARE(takeSent(spy), QList<Sent>());
}

void testUiRemote::pageButtonTapped_data() {
    QTest::addColumn<QString>("integrationId");
    QTest::addColumn<QStringList>("features");
    QTest::addColumn<QString>("sendCmd");

    QTest::newRow("IR remote") << QStringLiteral("uc.main") << QStringList{QStringLiteral("send")}
                               << QStringLiteral("remote.send");
    QTest::newRow("Bluetooth remote") << QStringLiteral("uc_bt.main")
                                      << QStringList{QStringLiteral("send_cmd"), QStringLiteral("send_key")}
                                      << QStringLiteral("remote.send_cmd");
    QTest::newRow("integration remote") << QStringLiteral("hass.main") << QStringList{QStringLiteral("send_cmd")}
                                        << QStringLiteral("remote.send_cmd");
}

void testUiRemote::pageButtonTapped() {
    QFETCH(QString, integrationId);
    QFETCH(QStringList, features);
    QFETCH(QString, sendCmd);

    QObject           parent;
    auto              remote = makeRemote(&parent, integrationId, features);
    CommandRecorder   spy(remote);
    const QVariantMap menu{{QStringLiteral("command"), QStringLiteral("MENU")}};

    remote->pageButtonTapped(QStringLiteral("MENU"), QVariantMap());
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(sendCmd, menu)});

    // the bulk entity load has no features: the command is right before they are fetched
    remote->updateFeatures<uc::ui::entity::RemoteFeatures::Enum>(QStringList());
    remote->pageButtonTapped(QStringLiteral("MENU"), QVariantMap());
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(sendCmd, menu)});

    // a configured entity command stays as it is
    remote->pageButtonTapped(QStringLiteral("remote.send"), menu);
    QCOMPARE(takeSent(spy), QList<Sent>{Sent(QStringLiteral("remote.send"), menu)});
}

QTEST_MAIN(testUiRemote)

#include "test_remote_entity.moc"

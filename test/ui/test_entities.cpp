// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QJsonDocument>
#include <QtTest>

#include "ui/entity/mediaPlayer.h"
#include "ui/entity/select.h"

using uc::ui::entity::MediaPlayer;
using uc::ui::entity::Select;
using uc::ui::entity::SelectStates;

/**
 * Select entity: option stepping and the text shown on the entity tile.
 *
 * The commands are executed by the integration driver, the UI only decides whether the driver has to
 * wrap around at the ends of the option list (`cycle` parameter of select_next / select_previous).
 */
class testUiEntities : public QObject {
    Q_OBJECT

 private slots:
    void cleanup();

    void select_nextWrapsAround();
    void select_previousWrapsAround();
    void select_firstAndLastSendNoParameters();
    void select_optionSendsTheChosenOption();

    void select_stateInfoShowsTheSelectedOption();
    void select_stateInfoShowsThePlaceholderWithoutOption();
    void select_stateInfoShowsTheStateWhenUnavailable();
    void select_stateInfoKeepsTheOptionAfterLanguageChange();

    void mediaPlayer_loadedWhilePlaying_showsThePositionByItsTimestamp();
    void mediaPlayer_nullPositionAndTimestamp_areNoPositionWithoutWarning();
    void mediaPlayer_malformedTimestamp_isLoggedAndTheCountStartsAtArrival();
    void mediaPlayer_off_clearsThePositionOfTheSameChange();

 private:
    static Select *createSelect(QObject *parent, const QString &currentOption = QStringLiteral("HDMI 1"),
                                const QString &state = QStringLiteral("ON"));
    static MediaPlayer *createMediaPlayer(QObject *parent, const QVariantMap &attributes);
};

// the clocks of the media players in a test, in milliseconds
static qint64 s_bootMs = 0;
static qint64 s_wallMs = 0;

static QStringList      s_warnings;
static QtMessageHandler s_previousHandler = nullptr;

static void collectWarnings(QtMsgType type, const QMessageLogContext &context, const QString &message) {
    if (type == QtWarningMsg) {
        s_warnings.append(message);
    }
    if (s_previousHandler) {
        s_previousHandler(type, context, message);
    }
}

void testUiEntities::cleanup() {
    MediaPlayer::setClocksForTest(nullptr, nullptr);
}

MediaPlayer *testUiEntities::createMediaPlayer(QObject *parent, const QVariantMap &attributes) {
    s_bootMs = 5000000;
    s_wallMs = QDateTime(QDate(2026, 12, 15), QTime(7, 30), Qt::UTC).toMSecsSinceEpoch();
    MediaPlayer::setClocksForTest([] { return s_bootMs; }, [] { return s_wallMs; });

    return new MediaPlayer(QStringLiteral("media_player.1"), QVariantMap(), QStringLiteral("en"), QString(), QString(),
                           QString(), QStringList(), true, attributes, QVariantMap(), QStringLiteral("integration-1"),
                           parent);
}

Select *testUiEntities::createSelect(QObject *parent, const QString &currentOption, const QString &state) {
    QVariantMap nameI18n;
    nameI18n.insert(QStringLiteral("en"), QStringLiteral("Input"));

    QVariantMap attributes;
    attributes.insert(QStringLiteral("state"), state);
    attributes.insert(QStringLiteral("current_option"), currentOption);
    attributes.insert(QStringLiteral("options"), QStringList({QStringLiteral("HDMI 1"), QStringLiteral("HDMI 2")}));

    return new Select(QStringLiteral("select-1"), nameI18n, QStringLiteral("en"), QString(), QString(), QString(), true,
                      attributes, QStringLiteral("integration-1"), parent);
}

// regression test: select_previous used to be sent with cycle=false while select_next cycled, so stepping
// backwards stopped at the first option while stepping forwards wrapped around
void testUiEntities::select_previousWrapsAround() {
    QObject    parent;
    Select    *select = createSelect(&parent);
    QSignalSpy spy(select, &Select::command);

    select->selectPrevious();

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(1).toString(), QStringLiteral("select.select_previous"));
    QCOMPARE(spy.at(0).at(2).toMap().value(QStringLiteral("cycle")), QVariant(true));
}

void testUiEntities::select_nextWrapsAround() {
    QObject    parent;
    Select    *select = createSelect(&parent);
    QSignalSpy spy(select, &Select::command);

    select->selectNext();

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(1).toString(), QStringLiteral("select.select_next"));
    QCOMPARE(spy.at(0).at(2).toMap().value(QStringLiteral("cycle")), QVariant(true));
}

void testUiEntities::select_firstAndLastSendNoParameters() {
    QObject    parent;
    Select    *select = createSelect(&parent);
    QSignalSpy spy(select, &Select::command);

    select->selectFirst();
    select->selectLast();

    QCOMPARE(spy.count(), 2);
    QCOMPARE(spy.at(0).at(1).toString(), QStringLiteral("select.select_first"));
    QVERIFY(spy.at(0).at(2).toMap().isEmpty());
    QCOMPARE(spy.at(1).at(1).toString(), QStringLiteral("select.select_last"));
    QVERIFY(spy.at(1).at(2).toMap().isEmpty());
}

void testUiEntities::select_optionSendsTheChosenOption() {
    QObject    parent;
    Select    *select = createSelect(&parent);
    QSignalSpy spy(select, &Select::command);

    select->selectOption(QStringLiteral("HDMI 2"));

    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toString(), QStringLiteral("select-1"));
    QCOMPARE(spy.at(0).at(1).toString(), QStringLiteral("select.select_option"));
    QCOMPARE(spy.at(0).at(2).toMap().value(QStringLiteral("option")).toString(), QStringLiteral("HDMI 2"));
}

void testUiEntities::select_stateInfoShowsTheSelectedOption() {
    QObject parent;
    Select *select = createSelect(&parent);

    QCOMPARE(select->getCurrentOption(), QStringLiteral("HDMI 1"));
    QCOMPARE(select->getStateInfo(), QStringLiteral("HDMI 1"));

    select->updateAttribute(QStringLiteral("Current_option"), QStringLiteral("HDMI 2"));

    QCOMPARE(select->getStateInfo(), QStringLiteral("HDMI 2"));
}

void testUiEntities::select_stateInfoShowsThePlaceholderWithoutOption() {
    QObject parent;
    Select *select = createSelect(&parent, QString());

    QVERIFY(select->getCurrentOption().isEmpty());
    QCOMPARE(select->getStateInfo(), QStringLiteral("None"));
}

void testUiEntities::select_stateInfoShowsTheStateWhenUnavailable() {
    QObject parent;
    Select *select = createSelect(&parent, QStringLiteral("HDMI 1"), QStringLiteral("UNAVAILABLE"));

    QCOMPARE(select->getState(), static_cast<int>(SelectStates::Unavailable));
    QCOMPARE(select->getStateInfo(), select->getStateAsString());
}

// regression test: a language change refreshed the tile with the entity state instead of the selected option
void testUiEntities::select_stateInfoKeepsTheOptionAfterLanguageChange() {
    QObject    parent;
    Select    *select = createSelect(&parent);
    QSignalSpy spy(select, &Select::stateInfoChanged);

    select->onLanguageChanged(QStringLiteral("de"));

    // the refresh is delayed until the new translations are installed
    QTRY_VERIFY_WITH_TIMEOUT(spy.count() > 0, 5000);
    QCOMPARE(select->getStateInfo(), QStringLiteral("HDMI 1"));
}

// regression test: the position of a player loaded in the middle of a track was shown as reported, ignoring that it was
// reported 2 minutes earlier
void testUiEntities::mediaPlayer_loadedWhilePlaying_showsThePositionByItsTimestamp() {
    QVariantMap attributes;
    attributes.insert(QStringLiteral("state"), QStringLiteral("PLAYING"));
    attributes.insert(QStringLiteral("media_duration"), 600);
    attributes.insert(QStringLiteral("media_position"), 0);
    // two minutes before the wall clock of createMediaPlayer()
    attributes.insert(QStringLiteral("media_position_updated_at"), QStringLiteral("2026-12-15T07:28:00.000000+00:00"));

    QObject      parent;
    MediaPlayer *player = createMediaPlayer(&parent, attributes);

    QCOMPARE(player->getMediaPosition(), 120);

    // and continues from there
    s_bootMs += 3000;
    QVERIFY(QMetaObject::invokeMethod(player, "onPositionTimerTimeout"));
    QCOMPARE(player->getMediaPosition(), 123);
}

// The core and Home Assistant send null for a player that has no position; the timestamp is then missing, which is
// not worth a warning, and the position is 0, as it was before timestamps
void testUiEntities::mediaPlayer_nullPositionAndTimestamp_areNoPositionWithoutWarning() {
    QVariantMap attributes;
    attributes.insert(QStringLiteral("state"), QStringLiteral("PLAYING"));
    attributes.insert(QStringLiteral("media_duration"), 600);
    attributes.insert(QStringLiteral("media_position"), 30);

    QObject      parent;
    MediaPlayer *player = createMediaPlayer(&parent, attributes);
    QCOMPARE(player->getMediaPosition(), 30);

    s_warnings.clear();
    s_previousHandler = qInstallMessageHandler(collectWarnings);

    const QVariantMap change =
        QJsonDocument::fromJson(R"({"media_position": null, "media_position_updated_at": null})").toVariant().toMap();
    for (auto i = change.cbegin(); i != change.cend(); ++i) {
        player->updateAttribute(uc::Util::FirstToUpper(i.key()), i.value());
    }
    player->attributesApplied();

    qInstallMessageHandler(s_previousHandler);
    s_previousHandler = nullptr;

    QCOMPARE(player->getMediaPosition(), 0);
    QVERIFY2(s_warnings.isEmpty(), qPrintable(s_warnings.join(QLatin1Char('\n'))));
}

void testUiEntities::mediaPlayer_malformedTimestamp_isLoggedAndTheCountStartsAtArrival() {
    QVariantMap attributes;
    attributes.insert(QStringLiteral("state"), QStringLiteral("PLAYING"));
    attributes.insert(QStringLiteral("media_duration"), 600);
    attributes.insert(QStringLiteral("media_position"), 30);

    QObject      parent;
    MediaPlayer *player = createMediaPlayer(&parent, attributes);

    QTest::ignoreMessage(QtWarningMsg, QRegularExpression(QStringLiteral("media_position_updated_at.*yesterday")));
    player->updateAttribute(QStringLiteral("Media_position"), 90);
    player->updateAttribute(QStringLiteral("Media_position_updated_at"), QStringLiteral("yesterday"));
    player->attributesApplied();
    QCOMPARE(player->getMediaPosition(), 90);

    s_bootMs += 2000;
    QVERIFY(QMetaObject::invokeMethod(player, "onPositionTimerTimeout"));
    QCOMPARE(player->getMediaPosition(), 92);
}

// A change with the state off and a position: the position is cleared with the other media attributes, as before the
// position was applied after the state
void testUiEntities::mediaPlayer_off_clearsThePositionOfTheSameChange() {
    QVariantMap attributes;
    attributes.insert(QStringLiteral("state"), QStringLiteral("PLAYING"));
    attributes.insert(QStringLiteral("media_duration"), 600);
    attributes.insert(QStringLiteral("media_position"), 30);

    QObject      parent;
    MediaPlayer *player = createMediaPlayer(&parent, attributes);
    QCOMPARE(player->getMediaPosition(), 30);

    player->updateAttribute(QStringLiteral("Media_position"), 45);
    player->updateAttribute(QStringLiteral("Media_position_updated_at"), QStringLiteral("2026-12-15T07:30:00Z"));
    player->updateAttribute(QStringLiteral("State"), QStringLiteral("OFF"));
    player->attributesApplied();

    QCOMPARE(player->getMediaPosition(), 0);
    QCOMPARE(player->getMediaDuration(), 0);

    // created off with a position
    attributes.insert(QStringLiteral("state"), QStringLiteral("OFF"));
    MediaPlayer *off = createMediaPlayer(&parent, attributes);
    QCOMPARE(off->getMediaPosition(), 0);
}

QTEST_GUILESS_MAIN(testUiEntities)

#include "test_entities.moc"

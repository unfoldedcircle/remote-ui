// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QPointer>
#include <QTemporaryFile>
#include <QWebSocket>
#include <QWebSocketServer>
#include <QtTest>

#include "config/config.h"
#include "core/core.h"
#include "ui/entity/activity.h"
#include "ui/entity/climate.h"
#include "ui/entity/entityController.h"
#include "ui/entity/light.h"
#include "ui/entity/mediaPlayer.h"
#include "ui/entity/number.h"
#include "ui/entity/remote.h"
#include "ui/entity/sensor.h"
#include "ui/mediaImageProvider.h"
#include "ui/notification.h"

// an unreachable address: the socket connection attempt is asynchronous and never completes during a test
static const QString kTestUrl = QStringLiteral("ws://127.0.0.1:1/ws");

static QStringList      s_warnings;
static QtMessageHandler s_previousHandler = nullptr;

static void collectWarnings(QtMsgType type, const QMessageLogContext& context, const QString& message) {
    if (type == QtWarningMsg) {
        s_warnings.append(message);
    }
    if (s_previousHandler) {
        s_previousHandler(type, context, message);
    }
}

/**
 * A core on a local WebSocket that accepts the UI, records its commands without answering them, and answers get_entity
 * with a remote with the feature `send_cmd`.
 */
class FakeCore {
 public:
    FakeCore() {
        QObject::connect(&m_server, &QWebSocketServer::newConnection, [this] {
            m_socket = m_server.nextPendingConnection();
            QObject::connect(m_socket, &QWebSocket::textMessageReceived,
                             [this](const QString& message) { onMessage(message); });
            m_socket->sendTextMessage(QStringLiteral(R"({"kind": "event", "msg": "auth_required", "msg_data": {}})"));
        });
        m_server.listen(QHostAddress::LocalHost);
    }

    QString url() const { return QStringLiteral("ws://127.0.0.1:%1/ws").arg(m_server.serverPort()); }

    // the msg_data of each execute_entity_command, in order
    QList<QVariantMap> commands;
    // the id of each requested entity, in order
    QStringList entityRequests;

    // answers the execute_entity_command requests so far
    void answerCommands() {
        for (const QVariantMap& request : m_unanswered) {
            answer(request, QStringLiteral("result"), QVariantMap());
        }
        m_unanswered.clear();
    }

 private:
    void answer(const QVariantMap& request, const QString& msg, const QVariantMap& data) {
        const QVariantMap response{
            {"kind", "resp"}, {"req_id", request.value("id")}, {"code", 200}, {"msg", msg}, {"msg_data", data}};
        m_socket->sendTextMessage(QString::fromUtf8(QJsonDocument::fromVariant(response).toJson()));
    }

    void onMessage(const QString& message) {
        const QVariantMap request = QJsonDocument::fromJson(message.toUtf8()).toVariant().toMap();
        const QString     msg = request.value("msg").toString();
        const QVariantMap data = request.value("msg_data").toMap();
        if (msg == QLatin1String("auth")) {
            answer(request, QStringLiteral("authentication"), QVariantMap());
        } else if (msg == QLatin1String("execute_entity_command")) {
            commands.append(data);
            m_unanswered.append(request);
        } else if (msg == QLatin1String("get_entity")) {
            const QString id = data.value("entity_id").toString();
            entityRequests.append(id);
            answer(request, QStringLiteral("entity"),
                   QVariantMap{{"entity_id", id},
                               {"entity_type", "remote"},
                               {"name", QVariantMap{{"en", "TV"}}},
                               {"features", QStringList{"send_cmd"}}});
        }
    }

    QWebSocketServer     m_server{QStringLiteral("core"), QWebSocketServer::NonSecureMode};
    QPointer<QWebSocket> m_socket;
    QList<QVariantMap>   m_unanswered;
};

/**
 * Only the entities the UI has asked for are kept in the controller, and an entity can be deleted while a
 * screen for it is still open. Everything that looks an entity up by id therefore has to cope with an id
 * that is not in the map: QHash::value hands out a null pointer for it.
 */
class testEntityController : public QObject {
    Q_OBJECT

 private slots:
    void initTestCase();
    void init();
    void cleanup();

    void setEntityName_unknownEntity_doesNotCrash();
    void setEntityName_deletedEntity_doesNotCrash();
    void setEntityIcon_unknownEntity_doesNotCrash();
    void setEntityName_knownEntity_doesNotWarn();

    void cancelTouchHolds_endsTheTouchHoldOfARemote();
    void heldPress_isNeverADuplicate();
    void heldPress_waitsForTheAnswerOfAMediaPlayer_data();
    void heldPress_waitsForTheAnswerOfAMediaPlayer();
    void loadFeatures_requestsUnknownFeaturesOnce();

    void voiceEnd_droppedPendingStart_reportsUnavailable();
    void voiceEnd_nothingPending_reportsNothing();

    void mediaPlayerRepeat_invalidAttribute_keepsModeAndSendsValidCommand();

    void activity_onAgainAfterReconnect_isNotStartedExternally();

    void config_reloadedDeviceName_isNotAnnouncedAgain();

    void climate_stateInfo_usesTheUnitOfTheEntity();
    void climate_stateInfo_followsTheUnitSystem();
    void climate_currentTemperature_zeroIsShownAndNullIsNotAvailable();
    void climate_modelIndex_isTheNearestTemperature();

    void binarySensor_valueIsTranslatedWhenRead();

    void mediaImageProvider_keepsTheArtworkOfManyPlayers();
    void mediaPlayer_browseMedia_returnsTheRequestIdThatTheAnswerCarries();
    void mediaImageProvider_evictsTheLeastRecentlyShownImage();

    void light_brightnessText_survivesUnavailable();

    void mediaPlayer_positionTimer_onlyAnnouncesAChange();

    void mediaPlayer_embeddedArtwork_isDecodedOnAWorkerThread();
    void mediaPlayer_deletedWhileArtworkIsDecoded_doesNotCrash();

    void number_failedSetValue_showsTheReportedValueAgain();
    void failedCommand_isReportedToTheEntity();

    void entityChange_climateOptions_areApplied();
    void entityChange_mediaPlayerOptions_areApplied();
    void entityChange_mediaPosition_isAppliedAfterTheState();
    void entityChange_withoutOptions_keepsTheOptions();

    void activity_readyCheck_isOnUnlessItIsFalse_data();
    void activity_readyCheck_isOnUnlessItIsFalse();
    void activity_touchSlider_isEnabledWithoutTheOption_data();
    void activity_touchSlider_isEnabledWithoutTheOption();

 private:
    static uc::core::Entity makeEntity(const QString& entityId);
    static QVariantMap      voiceStartParams(int sessionId);
    // a small PNG as a data URL, the way an integration embeds artwork in media_image_url
    static QString embeddedArtwork(const QColor& color);
    // the unreachable test socket warns about the connection on its own, so only the warnings of the entity
    // lookup are counted
    static int notLoadedWarnings(const QString& entityId);

    // the token the UI authenticates with at a FakeCore (UC_TOKEN_PATH)
    QTemporaryFile m_token;
};

void testEntityController::initTestCase() {
    QVERIFY(m_token.open());
    m_token.write("token");
    m_token.close();
    qputenv("UC_TOKEN_PATH", QFile::encodeName(m_token.fileName()));
}

int testEntityController::notLoadedWarnings(const QString& entityId) {
    int count = 0;

    for (const QString& warning : qAsConst(s_warnings)) {
        if (warning.contains(QStringLiteral("not loaded")) && warning.contains(entityId)) {
            count++;
        }
    }

    return count;
}

uc::core::Entity testEntityController::makeEntity(const QString& entityId) {
    uc::core::Entity entity;
    entity.id = entityId;
    entity.type = QStringLiteral("light");
    entity.name = QVariantMap({{QStringLiteral("en"), QStringLiteral("Ceiling light")}});
    entity.enabled = true;
    return entity;
}

void testEntityController::init() {
    s_warnings.clear();
    s_previousHandler = qInstallMessageHandler(collectWarnings);
}

void testEntityController::cleanup() {
    uc::ui::entity::MediaPlayer::setClocksForTest(nullptr, nullptr);
    qInstallMessageHandler(s_previousHandler);
    s_previousHandler = nullptr;
    s_warnings.clear();
}

void testEntityController::setEntityName_unknownEntity_doesNotCrash() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    // renaming an entity that was never loaded used to dereference the null pointer QHash::value returns
    controller.setEntityName(QStringLiteral("light.not_loaded"), QStringLiteral("New name"));

    QCOMPARE(notLoadedWarnings(QStringLiteral("light.not_loaded")), 1);
}

void testEntityController::setEntityName_deletedEntity_doesNotCrash() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    const QString entityId = QStringLiteral("light.deleted");
    controller.onEntityAdded(makeEntity(entityId));
    controller.onEntityDeleted(entityId);

    controller.setEntityName(entityId, QStringLiteral("New name"));

    QCOMPARE(notLoadedWarnings(entityId), 1);
}

void testEntityController::setEntityIcon_unknownEntity_doesNotCrash() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    controller.setEntityIcon(QStringLiteral("light.not_loaded"), QStringLiteral("uc:lightbulb"));

    QCOMPARE(notLoadedWarnings(QStringLiteral("light.not_loaded")), 1);
}

void testEntityController::setEntityName_knownEntity_doesNotWarn() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    const QString entityId = QStringLiteral("light.loaded");
    controller.onEntityAdded(makeEntity(entityId));

    controller.setEntityName(entityId, QStringLiteral("New name"));
    controller.setEntityIcon(entityId, QStringLiteral("uc:lightbulb"));

    // a loaded entity takes the regular path: the request is built and handed to the core, which is not
    // connected in a test and reports that separately - nothing warns about a missing entity
    QCOMPARE(notLoadedWarnings(entityId), 0);
}

QString testEntityController::embeddedArtwork(const QColor& color) {
    QImage image(64, 64, QImage::Format_RGB32);
    image.fill(color);

    QByteArray png;
    QBuffer    buffer(&png);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");

    return QStringLiteral("data:image/png;base64,") + QString::fromLatin1(png.toBase64());
}

QVariantMap testEntityController::voiceStartParams(int sessionId) {
    QVariantMap params;
    params.insert(QStringLiteral("session_id"), sessionId);
    params.insert(QStringLiteral("speech_response"), true);
    params.insert(QStringLiteral("timeout"), 15);
    return params;
}

/**
 * A voice_start that failed around a wakeup stays pending for the resume window. Ending the session drops it,
 * and the overlay is told so at once: the dropped start never reaches the assistant, so nothing else would
 * answer the session before the overlay's own timeout.
 */
void testEntityController::voiceEnd_droppedPendingStart_reportsUnavailable() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 2);

    const QString entityId = QStringLiteral("uc.main:voice");
    QSignalSpy    errors(&controller, &uc::ui::EntityController::voiceAssistantCommandError);

    // the remote went to sleep: a command that fails from here on is one to send again after the wakeup
    controller.onPowerModeChanged(uc::core::PowerEnums::PowerMode::SUSPEND);

    // the core is not connected in a test, so the start fails right away and is scheduled to be sent again
    controller.onEntityCommand(entityId, QStringLiteral("voice_start"), voiceStartParams(1));
    QCOMPARE(errors.count(), 0);

    controller.onEntityCommand(entityId, QStringLiteral("voice_end"), QVariantMap());

    QCOMPARE(errors.count(), 1);
    QCOMPARE(errors.at(0).at(0).toString(), entityId);
    QCOMPARE(errors.at(0).at(1).toInt(), 503);

    // the dropped start is not sent again: waiting past the resend delay reports no second failure
    QTest::qWait(700);
    QCOMPARE(errors.count(), 1);
}

void testEntityController::voiceEnd_nothingPending_reportsNothing() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 2);
    // outside a resume window the failed voice_end goes to the "not responding" notification, which needs
    // the notification singleton
    uc::ui::Notification notification;

    QSignalSpy errors(&controller, &uc::ui::EntityController::voiceAssistantCommandError);

    // a normal session end: the start was acknowledged long ago, nothing is pending
    controller.onEntityCommand(QStringLiteral("uc.main:voice"), QStringLiteral("voice_end"), QVariantMap());

    QCOMPARE(errors.count(), 0);
}

/**
 * An unknown repeat value converts to -1, which is no repeat mode. Stored as the current mode it made repeat()
 * fall through its switch and send a variable that was never assigned.
 */
void testEntityController::mediaPlayerRepeat_invalidAttribute_keepsModeAndSendsValidCommand() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);
    // the core is not connected in a test: the failed command goes to the "not responding" notification, which
    // needs the notification singleton
    uc::ui::Notification notification;

    const QString    entityId = QStringLiteral("media_player.living_room");
    uc::core::Entity entity = makeEntity(entityId);
    entity.type = QStringLiteral("Media_player");
    controller.onEntityAdded(entity);

    auto mediaPlayer = qobject_cast<uc::ui::entity::MediaPlayer*>(controller.get(entityId));
    QVERIFY(mediaPlayer);
    QCOMPARE(mediaPlayer->getRepeat(), static_cast<int>(uc::ui::entity::MediaPlayerRepeatMode::OFF));

    mediaPlayer->updateAttribute(QStringLiteral("Repeat"), QStringLiteral("SOMETIMES"));
    QCOMPARE(mediaPlayer->getRepeat(), static_cast<int>(uc::ui::entity::MediaPlayerRepeatMode::OFF));

    mediaPlayer->updateAttribute(QStringLiteral("Repeat"), QVariant());
    QCOMPARE(mediaPlayer->getRepeat(), static_cast<int>(uc::ui::entity::MediaPlayerRepeatMode::OFF));

    // the core API documents upper case values, an integration sending lower case is understood as well
    mediaPlayer->updateAttribute(QStringLiteral("Repeat"), QStringLiteral("all"));
    QCOMPARE(mediaPlayer->getRepeat(), static_cast<int>(uc::ui::entity::MediaPlayerRepeatMode::ALL));

    QSignalSpy commands(mediaPlayer, &uc::ui::entity::Base::command);
    mediaPlayer->repeat();

    QCOMPARE(commands.count(), 1);
    QCOMPARE(commands.at(0).at(2).toMap().value(QStringLiteral("repeat")).toString(), QStringLiteral("OFF"));
}

/**
 * Every entity is set to Unavailable while the core is disconnected, and its state is reported again after the
 * reconnect. An activity that was running all along must not be announced as started by someone else, which
 * opens its screen when the user has that option on.
 */
void testEntityController::activity_onAgainAfterReconnect_isNotStartedExternally() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    const QString    entityId = QStringLiteral("activity.watch_tv");
    uc::core::Entity entity = makeEntity(entityId);
    entity.type = QStringLiteral("Activity");
    entity.attributes = QVariantMap({{QStringLiteral("state"), QStringLiteral("ON")}});
    controller.onEntityAdded(entity);

    auto activity = qobject_cast<uc::ui::entity::Activity*>(controller.get(entityId));
    QVERIFY(activity);
    QCOMPARE(activity->getState(), static_cast<int>(uc::ui::entity::ActivityStates::On));

    QSignalSpy startedExternally(activity, &uc::ui::entity::Activity::startedExternally);

    // what EntityController::onCoreDisconnected() does to every entity, and the reload after the reconnect
    activity->setState(uc::ui::entity::ActivityStates::Unavailable);
    activity->updateAttribute(QStringLiteral("State"), QStringLiteral("ON"));
    QCOMPARE(activity->getState(), static_cast<int>(uc::ui::entity::ActivityStates::On));
    QCOMPARE(startedExternally.count(), 0);

    // an activity that was off and is started by another client is still reported
    activity->updateAttribute(QStringLiteral("State"), QStringLiteral("OFF"));
    activity->updateAttribute(QStringLiteral("State"), QStringLiteral("ON"));
    QCOMPARE(startedExternally.count(), 1);

    // also when it was started while the connection was down
    activity->updateAttribute(QStringLiteral("State"), QStringLiteral("OFF"));
    activity->setState(uc::ui::entity::ActivityStates::Unavailable);
    activity->updateAttribute(QStringLiteral("State"), QStringLiteral("ON"));
    QCOMPARE(startedExternally.count(), 2);
}

/**
 * The onboarding reads deviceNameChanged(true) as "the name was accepted" and moves to the next step. The
 * configuration is loaded again after every reconnect, which must not look like that.
 */
void testEntityController::config_reloadedDeviceName_isNotAnnouncedAgain() {
    uc::core::Api api(kTestUrl);
    uc::Config    config(&api);

    QSignalSpy nameChanged(&config, &uc::Config::deviceNameChanged);

    uc::core::cfgDevice device;
    device.name = QStringLiteral("Living room remote");

    emit api.cfgDeviceChanged(device);
    QCOMPARE(nameChanged.count(), 1);
    QCOMPARE(config.getDeviceName(), device.name);

    // the same configuration again
    emit api.cfgDeviceChanged(device);
    QCOMPARE(nameChanged.count(), 1);

    device.name = QStringLiteral("Bedroom remote");
    emit api.cfgDeviceChanged(device);
    QCOMPARE(nameChanged.count(), 2);
    QCOMPARE(config.getDeviceName(), device.name);
}

/**
 * The attributes of a climate entity are applied before its temperature unit is known. The temperature in the
 * state info, which the entity tile shows, was built with the Celsius label at that point and kept it.
 */
void testEntityController::climate_stateInfo_usesTheUnitOfTheEntity() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    const QString    entityId = QStringLiteral("climate.living_room");
    uc::core::Entity entity = makeEntity(entityId);
    entity.type = QStringLiteral("Climate");
    entity.options = QVariantMap({{QStringLiteral("temperature_unit"), QStringLiteral("FAHRENHEIT")}});
    entity.attributes = QVariantMap({{QStringLiteral("current_temperature"), 72}});
    controller.onEntityAdded(entity);

    auto climate = qobject_cast<uc::ui::entity::Climate*>(controller.get(entityId));
    QVERIFY(climate);
    QVERIFY2(climate->getStateInfo().contains(QStringLiteral("72°F")), qPrintable(climate->getStateInfo()));
}

void testEntityController::climate_stateInfo_followsTheUnitSystem() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    // no temperature_unit option: the entity follows the unit system of the remote
    const QString    entityId = QStringLiteral("climate.bedroom");
    uc::core::Entity entity = makeEntity(entityId);
    entity.type = QStringLiteral("Climate");
    entity.attributes = QVariantMap({{QStringLiteral("current_temperature"), 21}});
    controller.onEntityAdded(entity);

    auto climate = qobject_cast<uc::ui::entity::Climate*>(controller.get(entityId));
    QVERIFY(climate);
    QVERIFY2(climate->getStateInfo().contains(QStringLiteral("21°C")), qPrintable(climate->getStateInfo()));

    QSignalSpy stateInfoChanged(climate, &uc::ui::entity::Base::stateInfoChanged);
    climate->onUnitSystemChanged(uc::Config::UnitSystems::Us);

    // the value is the one the integration reported, only the label follows the unit
    QVERIFY2(climate->getStateInfo().contains(QStringLiteral("21°F")), qPrintable(climate->getStateInfo()));
    QCOMPARE(stateInfoChanged.count(), 1);
}

/**
 * An integration that reconnects reports its lights as unavailable for a moment. A light that comes back on with
 * the brightness it had before must still show the percentage on its tile.
 */
void testEntityController::light_brightnessText_survivesUnavailable() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    const QString    entityId = QStringLiteral("light.desk");
    uc::core::Entity entity = makeEntity(entityId);
    entity.type = QStringLiteral("Light");
    controller.onEntityAdded(entity);

    auto light = qobject_cast<uc::ui::entity::Light*>(controller.get(entityId));
    QVERIFY(light);

    light->updateAttribute(QStringLiteral("State"), QStringLiteral("ON"));
    light->updateAttribute(QStringLiteral("Brightness"), 128);
    QVERIFY2(light->getStateInfo().contains(QStringLiteral("50%")), qPrintable(light->getStateInfo()));

    light->updateAttribute(QStringLiteral("State"), QStringLiteral("UNAVAILABLE"));
    QVERIFY2(!light->getStateInfo().contains(QStringLiteral("%")), qPrintable(light->getStateInfo()));

    light->updateAttribute(QStringLiteral("State"), QStringLiteral("ON"));
    light->updateAttribute(QStringLiteral("Brightness"), 128);
    QVERIFY2(light->getStateInfo().contains(QStringLiteral("50%")), qPrintable(light->getStateInfo()));
}

/**
 * The position of a playing media player is refreshed once a second. Live content has no duration and the
 * position stands still, as it does at the end of the media: that is not a change to announce every second.
 */
void testEntityController::mediaPlayer_positionTimer_onlyAnnouncesAChange() {
    static qint64 bootMs = 5000000;
    uc::ui::entity::MediaPlayer::setClocksForTest([] { return bootMs; }, [] { return qint64(1797319800000); });

    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    const QString    entityId = QStringLiteral("media_player.tv");
    uc::core::Entity entity = makeEntity(entityId);
    entity.type = QStringLiteral("Media_player");
    controller.onEntityAdded(entity);

    auto mediaPlayer = qobject_cast<uc::ui::entity::MediaPlayer*>(controller.get(entityId));
    QVERIFY(mediaPlayer);

    QSignalSpy positionChanged(mediaPlayer, &uc::ui::entity::MediaPlayer::mediaPositionChanged);

    uc::core::Entity change;
    change.id = entityId;
    change.type = entity.type;
    change.attributes = QVariantMap({{QStringLiteral("state"), QStringLiteral("PLAYING")}});
    controller.onEntityChanged(entityId, change);

    // no duration
    bootMs += 1000;
    QVERIFY(QMetaObject::invokeMethod(mediaPlayer, "onPositionTimerTimeout"));
    QCOMPARE(positionChanged.count(), 0);
    QCOMPARE(mediaPlayer->getMediaPosition(), 0);

    change.attributes = QVariantMap({{QStringLiteral("media_duration"), 3}, {QStringLiteral("media_position"), 1}});
    controller.onEntityChanged(entityId, change);
    QCOMPARE(mediaPlayer->getMediaPosition(), 1);
    positionChanged.clear();

    bootMs += 1000;
    QVERIFY(QMetaObject::invokeMethod(mediaPlayer, "onPositionTimerTimeout"));
    QCOMPARE(mediaPlayer->getMediaPosition(), 2);
    bootMs += 1000;
    QVERIFY(QMetaObject::invokeMethod(mediaPlayer, "onPositionTimerTimeout"));
    QCOMPARE(mediaPlayer->getMediaPosition(), 3);
    QCOMPARE(positionChanged.count(), 2);

    // the end of the media
    bootMs += 1000;
    QVERIFY(QMetaObject::invokeMethod(mediaPlayer, "onPositionTimerTimeout"));
    QCOMPARE(mediaPlayer->getMediaPosition(), 3);
    QCOMPARE(positionChanged.count(), 2);
}

/**
 * A change applies the state before position and timestamp, so the age of a position counts for a player that starts
 * playing with it; the same position and timestamp loaded again, e.g. after a wakeup, do not restart the count.
 */
void testEntityController::entityChange_mediaPosition_isAppliedAfterTheState() {
    static qint64 bootMs = 5000000;
    // 2026-12-15T07:30:00Z
    uc::ui::entity::MediaPlayer::setClocksForTest([] { return bootMs; }, [] { return qint64(1797319800000); });

    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    const QString    entityId = QStringLiteral("media_player.speaker");
    uc::core::Entity entity = makeEntity(entityId);
    entity.type = QStringLiteral("Media_player");
    entity.attributes = QVariantMap({{QStringLiteral("state"), QStringLiteral("PAUSED")}});
    controller.onEntityAdded(entity);

    auto mediaPlayer = qobject_cast<uc::ui::entity::MediaPlayer*>(controller.get(entityId));
    QVERIFY(mediaPlayer);

    uc::core::Entity change;
    change.id = entityId;
    change.type = entity.type;
    change.attributes = QVariantMap(
        {{QStringLiteral("state"), QStringLiteral("PLAYING")},
         {QStringLiteral("media_duration"), 600},
         {QStringLiteral("media_position"), 10},
         {QStringLiteral("media_position_updated_at"), QStringLiteral("2026-12-15T07:28:00.000000+00:00")}});
    controller.onEntityChanged(entityId, change);
    QCOMPARE(mediaPlayer->getMediaPosition(), 130);

    bootMs += 60000;
    controller.onEntityChanged(entityId, change);
    QCOMPARE(mediaPlayer->getMediaPosition(), 190);
}

/**
 * The artwork is decoded and its average colour computed on a thread of the global pool; the result is applied
 * on the GUI thread, where the media player lives.
 */
void testEntityController::mediaPlayer_embeddedArtwork_isDecodedOnAWorkerThread() {
    uc::core::Api              api(kTestUrl);
    uc::ui::EntityController   controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);
    uc::ui::MediaImageProvider provider;

    const QString    entityId = QStringLiteral("media_player.art");
    uc::core::Entity entity = makeEntity(entityId);
    entity.type = QStringLiteral("Media_player");
    controller.onEntityAdded(entity);

    auto mediaPlayer = qobject_cast<uc::ui::entity::MediaPlayer*>(controller.get(entityId));
    QVERIFY(mediaPlayer);

    QSignalSpy imageChanged(mediaPlayer, &uc::ui::entity::MediaPlayer::mediaImageChanged);
    mediaPlayer->updateAttribute(QStringLiteral("Media_image_url"), embeddedArtwork(QColor(200, 30, 30)));

    QVERIFY(imageChanged.wait(5000));
    QVERIFY(mediaPlayer->getMediaImage().startsWith(QStringLiteral("image://media-art/")));
    // the artwork is red: so is its average colour
    QVERIFY(mediaPlayer->getMediaImageColor().red() > mediaPlayer->getMediaImageColor().blue());
}

/**
 * An entity can be removed while its artwork is still being decoded, e.g. by the reload after a reconnect. The
 * worker used to check and dereference a QPointer from its own thread, which races with the deletion on the GUI
 * thread; it now only reads a shared counter and the result is dropped on the GUI thread.
 */
void testEntityController::mediaPlayer_deletedWhileArtworkIsDecoded_doesNotCrash() {
    uc::core::Api              api(kTestUrl);
    uc::ui::EntityController   controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);
    uc::ui::MediaImageProvider provider;

    for (int round = 0; round < 20; round++) {
        const QString    entityId = QStringLiteral("media_player.art%1").arg(round);
        uc::core::Entity entity = makeEntity(entityId);
        entity.type = QStringLiteral("Media_player");
        controller.onEntityAdded(entity);

        auto mediaPlayer = qobject_cast<uc::ui::entity::MediaPlayer*>(controller.get(entityId));
        QVERIFY(mediaPlayer);

        mediaPlayer->updateAttribute(QStringLiteral("Media_image_url"), embeddedArtwork(QColor(30, 30, 200)));
        // the entity is removed right away: the controller deletes it 100 ms later, while the decoding is still
        // running or about to deliver its result
        controller.onEntityDeleted(entityId);
        QTest::qWait(round % 2 == 0 ? 110 : 10);
    }

    QThreadPool::globalInstance()->waitForDone(5000);
    // the queued results of the deleted players are delivered and dropped
    QTest::qWait(200);
}

/**
 * 0 is a temperature like any other and is shown. A device that measures the temperature but has none to report
 * (null) shows "—" instead, like the cover does for an unknown position.
 */
void testEntityController::climate_currentTemperature_zeroIsShownAndNullIsNotAvailable() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    const QString    entityId = QStringLiteral("climate.freezer");
    uc::core::Entity entity = makeEntity(entityId);
    entity.type = QStringLiteral("Climate");
    entity.features = QStringList({QStringLiteral("Current_temperature")});
    controller.onEntityAdded(entity);

    auto climate = qobject_cast<uc::ui::entity::Climate*>(controller.get(entityId));
    QVERIFY(climate);

    // nothing reported yet
    QVERIFY(!climate->isCurrentTemperatureAvailable());
    QVERIFY2(climate->getStateInfo().contains(QStringLiteral("\u2014")), qPrintable(climate->getStateInfo()));

    climate->updateAttribute(QStringLiteral("Current_temperature"), 0);
    QVERIFY(climate->isCurrentTemperatureAvailable());
    QVERIFY2(climate->getStateInfo().contains(QStringLiteral("0°C")), qPrintable(climate->getStateInfo()));

    climate->updateAttribute(QStringLiteral("Current_temperature"), QVariant());
    QVERIFY(!climate->isCurrentTemperatureAvailable());
    QVERIFY2(climate->getStateInfo().contains(QStringLiteral("\u2014")), qPrintable(climate->getStateInfo()));
    QVERIFY2(!climate->getStateInfo().contains(QStringLiteral("°C")), qPrintable(climate->getStateInfo()));

    climate->updateAttribute(QStringLiteral("Current_temperature"), -18.5);
    QVERIFY(climate->isCurrentTemperatureAvailable());
    QVERIFY2(climate->getStateInfo().contains(QStringLiteral("-18.5°C")), qPrintable(climate->getStateInfo()));

    // a device that does not measure the temperature shows no temperature part at all
    const QString    heaterId = QStringLiteral("climate.heater");
    uc::core::Entity heater = makeEntity(heaterId);
    heater.type = QStringLiteral("Climate");
    controller.onEntityAdded(heater);
    auto heaterObj = qobject_cast<uc::ui::entity::Climate*>(controller.get(heaterId));
    QVERIFY(heaterObj);
    QVERIFY2(!heaterObj->getStateInfo().contains(QStringLiteral("\u2014")), qPrintable(heaterObj->getStateInfo()));
}

/**
 * A binary sensor reports on/off, the UI shows a text for its device class. The text is produced when the value
 * is read, so that it follows a language change and a device class that arrives after the value.
 */
void testEntityController::binarySensor_valueIsTranslatedWhenRead() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    const QString    entityId = QStringLiteral("sensor.front_door");
    uc::core::Entity entity = makeEntity(entityId);
    entity.type = QStringLiteral("Sensor");
    entity.deviceClass = QStringLiteral("Binary");
    controller.onEntityAdded(entity);

    auto sensor = qobject_cast<uc::ui::entity::Sensor*>(controller.get(entityId));
    QVERIFY(sensor);
    // no value yet: nothing, not "off"
    QCOMPARE(sensor->getValue(), QString());

    QSignalSpy valueChanged(sensor, &uc::ui::entity::Sensor::valueChanged);

    sensor->updateAttribute(QStringLiteral("Value"), QStringLiteral("on"));
    QCOMPARE(sensor->getValue(), QStringLiteral("On"));

    // the device class arrives after the value: the text follows it
    sensor->updateAttribute(QStringLiteral("Unit"), QStringLiteral("door"));
    QCOMPARE(sensor->getValue(), QStringLiteral("Opened"));
    QCOMPARE(sensor->getStateInfo(), QStringLiteral("Opened"));
    QCOMPARE(valueChanged.count(), 2);

    sensor->updateAttribute(QStringLiteral("Value"), QStringLiteral("off"));
    QCOMPARE(sensor->getValue(), QStringLiteral("Closed"));
}

/**
 * A remote has dozens of media players, each with one artwork in the provider's cache. The cache used to hold 12
 * images of any size: the 13th player lost its artwork while its tile still pointed at the cache.
 */
void testEntityController::mediaImageProvider_keepsTheArtworkOfManyPlayers() {
    uc::ui::MediaImageProvider provider;

    // typical artwork: 500x500, about 1 MiB
    QImage artwork(500, 500, QImage::Format_ARGB32);
    artwork.fill(Qt::darkCyan);

    QStringList keys;
    for (int i = 0; i < 41; i++) {
        keys.append(provider.storeImage(QStringLiteral("media_player.%1").arg(i), 1, artwork));
    }

    for (const QString& key : qAsConst(keys)) {
        QSize size;
        QVERIFY2(!provider.requestImage(key, &size, QSize()).isNull(), qPrintable(key));
    }
}

void testEntityController::mediaImageProvider_evictsTheLeastRecentlyShownImage() {
    uc::ui::MediaImageProvider provider;

    // the largest artwork the entity keeps: 1024x1024, 4 MiB, twelve of them fill the 48 MiB budget
    QImage artwork(1024, 1024, QImage::Format_ARGB32);
    artwork.fill(Qt::darkRed);

    QStringList keys;
    for (int i = 0; i < 12; i++) {
        keys.append(provider.storeImage(QStringLiteral("media_player.%1").arg(i), 1, artwork));
    }

    // the first one is shown again: it is no longer the one to go
    QSize size;
    QVERIFY(!provider.requestImage(keys.first(), &size, QSize()).isNull());

    const QString thirteenth = provider.storeImage(QStringLiteral("media_player.12"), 1, artwork);

    QVERIFY(!provider.requestImage(keys.first(), &size, QSize()).isNull());
    QVERIFY(provider.requestImage(keys.at(1), &size, QSize()).isNull());
    QVERIFY(!provider.requestImage(thirteenth, &size, QSize()).isNull());
}

/**
 * The media browser keeps the id of the request each of its pages waits for, so that a late answer lands on the
 * page that asked, or nowhere when that page was left. browseMedia() returns the id the controller assigned, and
 * the result and error signals carry it.
 */
void testEntityController::mediaPlayer_browseMedia_returnsTheRequestIdThatTheAnswerCarries() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    const QString    entityId = QStringLiteral("media_player.browser");
    uc::core::Entity entity = makeEntity(entityId);
    entity.type = QStringLiteral("Media_player");
    controller.onEntityAdded(entity);

    auto mediaPlayer = qobject_cast<uc::ui::entity::MediaPlayer*>(controller.get(entityId));
    QVERIFY(mediaPlayer);

    QSignalSpy errors(mediaPlayer, &uc::ui::entity::MediaPlayer::mediaBrowseError);
    QSignalSpy results(mediaPlayer, &uc::ui::entity::MediaPlayer::browseMediaResult);

    // not connected to a core: the request cannot be sent, which is reported with the same id, -1
    const int requestId = mediaPlayer->browseMedia(QStringLiteral("folder"), QStringLiteral("directory"), 10, 1);
    QCOMPARE(requestId, -1);
    QCOMPARE(errors.count(), 1);
    QCOMPARE(errors.at(0).at(0).toInt(), -1);
    QCOMPARE(errors.at(0).at(1).toInt(), 503);

    // an answer names its request
    uc::core::BrowseMediaItem item;
    item.title = QStringLiteral("Folder");
    mediaPlayer->onBrowseMediaResult(42, item, uc::core::Pagination());
    QCOMPARE(results.count(), 1);
    QCOMPARE(results.at(0).at(0).toInt(), 42);
    QCOMPARE(results.at(0).at(1).toMap().value(QStringLiteral("title")).toString(), QStringLiteral("Folder"));
}

/**
 * The climate screen positions its temperature list on the target temperature and sends the entry of the
 * list the user moves to. A target that is not on the step grid, or outside the range, gave index -1: the next
 * key press then sent NaN, or the highest temperature of the list.
 */
void testEntityController::climate_modelIndex_isTheNearestTemperature() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    const QString    entityId = QStringLiteral("climate.thermostat");
    uc::core::Entity entity = makeEntity(entityId);
    entity.type = QStringLiteral("Climate");
    entity.options = QVariantMap({{QStringLiteral("min_temperature"), 10},
                                  {QStringLiteral("max_temperature"), 30},
                                  {QStringLiteral("target_temperature_step"), 0.5}});
    controller.onEntityAdded(entity);

    auto climate = qobject_cast<uc::ui::entity::Climate*>(controller.get(entityId));
    QVERIFY(climate);

    const QVariantList model = climate->getModel();
    QVERIFY(!model.isEmpty());
    auto valueAt = [&model](int index) { return model.at(index).toFloat(); };

    // on the grid
    QCOMPARE(valueAt(climate->getModelIndexFromTemperature(21.5f)), 21.5f);
    // off the grid: the nearest step
    QCOMPARE(valueAt(climate->getModelIndexFromTemperature(21.3f)), 21.5f);
    QCOMPARE(valueAt(climate->getModelIndexFromTemperature(21.2f)), 21.0f);
    // outside the range: the end of the list
    QCOMPARE(valueAt(climate->getModelIndexFromTemperature(35.0f)), 30.0f);
    QCOMPARE(valueAt(climate->getModelIndexFromTemperature(-5.0f)), 10.0f);
}

/**
 * A number shows the value set until the driver confirms it. A command that failed is never confirmed: the
 * controller tells the entity, and the reported value shows again next to the error message instead of three
 * seconds later.
 */
void testEntityController::number_failedSetValue_showsTheReportedValueAgain() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);
    uc::ui::Notification     notification;

    uc::core::Entity entity = makeEntity(QStringLiteral("number-1"));
    entity.type = QStringLiteral("Number");
    entity.attributes.insert(QStringLiteral("state"), QStringLiteral("ON"));
    entity.attributes.insert(QStringLiteral("value"), 10);
    controller.onEntityAdded(entity);

    auto* number = qobject_cast<uc::ui::entity::Number*>(controller.get(entity.id));
    QVERIFY(number);
    QCOMPARE(number->getValue(), 10.0);

    // the core is not connected in a test: the command fails while it is being sent
    number->setValue(40);

    QCOMPARE(number->getValue(), 10.0);
}

/**
 * A toggle item shows the new state at once. A command that failed is never confirmed: the entity reports the
 * failure with its command, so the item shows the entity state again next to the error message.
 */
void testEntityController::failedCommand_isReportedToTheEntity() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);
    uc::ui::Notification     notification;

    uc::core::Entity entity = makeEntity(QStringLiteral("light-1"));
    entity.attributes.insert(QStringLiteral("state"), QStringLiteral("OFF"));
    controller.onEntityAdded(entity);

    auto* light = qobject_cast<uc::ui::entity::Base*>(controller.get(entity.id));
    QVERIFY(light);
    QSignalSpy results(light, &uc::ui::entity::Base::commandResult);

    // the core is not connected in a test: the command fails while it is being sent
    controller.onEntityCommand(entity.id, QStringLiteral("light.on"), QVariantMap());

    QCOMPARE(results.count(), 1);
    QCOMPARE(results.at(0).at(0).toString(), QStringLiteral("light.on"));
    QCOMPARE(results.at(0).at(1).toBool(), false);
}

/**
 * ready_check is a boolean option with the default true. A core that sends it as null, or a value of another
 * type, means the default: reading it as false would start and stop the activity without the readiness check.
 */
void testEntityController::activity_readyCheck_isOnUnlessItIsFalse_data() {
    QTest::addColumn<bool>("provided");
    QTest::addColumn<QVariant>("value");
    QTest::addColumn<bool>("expected");

    QTest::newRow("missing") << false << QVariant() << true;
    QTest::newRow("null") << true << QVariant() << true;
    QTest::newRow("null pointer") << true << QVariant::fromValue(nullptr) << true;
    QTest::newRow("true") << true << QVariant(true) << true;
    QTest::newRow("false") << true << QVariant(false) << false;
    QTest::newRow("not a boolean") << true << QVariant(QStringLiteral("false")) << true;
    QTest::newRow("a number") << true << QVariant(0) << true;
}

void testEntityController::activity_readyCheck_isOnUnlessItIsFalse() {
    QFETCH(bool, provided);
    QFETCH(QVariant, value);
    QFETCH(bool, expected);

    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    QVariantMap options;
    if (provided) {
        options.insert(QStringLiteral("ready_check"), value);
    }

    // the options the activity is loaded with
    uc::core::Entity entity = makeEntity(QStringLiteral("activity.watch_tv"));
    entity.type = QStringLiteral("Activity");
    entity.options = options;
    controller.onEntityAdded(entity);

    auto activity = qobject_cast<uc::ui::entity::Activity*>(controller.get(entity.id));
    QVERIFY(activity);
    QCOMPARE(activity->getReadyCheck(), expected);

    // an option update, after the check was turned off
    activity->updateOptions(QVariantMap({{QStringLiteral("ready_check"), false}}));
    QCOMPARE(activity->getReadyCheck(), false);
    if (provided) {
        activity->updateOptions(options);
        QCOMPARE(activity->getReadyCheck(), expected);
    }
}

/**
 * An activity without a touch_slider option has the touch slider enabled with the default slider feature, as the
 * Core-API documents it. Reading a missing option as disabled left the slider without a function on such an activity.
 */
void testEntityController::activity_touchSlider_isEnabledWithoutTheOption_data() {
    QTest::addColumn<bool>("provided");
    QTest::addColumn<QVariantMap>("value");
    QTest::addColumn<bool>("expected");

    QTest::newRow("missing") << false << QVariantMap() << true;
    QTest::newRow("enabled") << true << QVariantMap({{QStringLiteral("enabled"), true}}) << true;
    QTest::newRow("disabled") << true << QVariantMap({{QStringLiteral("enabled"), false}}) << false;
}

void testEntityController::activity_touchSlider_isEnabledWithoutTheOption() {
    QFETCH(bool, provided);
    QFETCH(QVariantMap, value);
    QFETCH(bool, expected);

    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    QVariantMap options;
    if (provided) {
        options.insert(QStringLiteral("touch_slider"), value);
    }

    // the options the activity is loaded with
    uc::core::Entity entity = makeEntity(QStringLiteral("activity.watch_tv"));
    entity.type = QStringLiteral("Activity");
    entity.options = options;
    controller.onEntityAdded(entity);

    auto activity = qobject_cast<uc::ui::entity::Activity*>(controller.get(entity.id));
    QVERIFY(activity);
    auto sliderConfig = qobject_cast<uc::ui::entity::ActivitySliderConfig*>(activity->getSliderConfig());
    QVERIFY(sliderConfig);
    QCOMPARE(sliderConfig->getEnabled(), expected);
    QCOMPARE(sliderConfig->getEntityId(), QStringLiteral("default"));
    QCOMPARE(sliderConfig->getEntityFeature(), QStringLiteral("default"));

    // an option update without the touch slider keeps it
    activity->updateOptions(QVariantMap({{QStringLiteral("ready_check"), false}}));
    QCOMPARE(sliderConfig->getEnabled(), expected);
}

/**
 * The options of an entity change event were only applied by a few entity types. A climate entity kept the unit,
 * range and step it was loaded with until it was deleted or the UI restarted.
 */
void testEntityController::entityChange_climateOptions_areApplied() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    uc::core::Entity entity = makeEntity(QStringLiteral("climate.living_room"));
    entity.type = QStringLiteral("Climate");
    entity.attributes = QVariantMap({{QStringLiteral("current_temperature"), 72}});
    controller.onEntityAdded(entity);

    auto climate = qobject_cast<uc::ui::entity::Climate*>(controller.get(entity.id));
    QVERIFY(climate);
    QCOMPARE(climate->getTemperatureLabel(), QStringLiteral("°C"));
    QCOMPARE(climate->getFanModes(), QStringList());

    QSignalSpy modelSpy(climate, &uc::ui::entity::Climate::modelChanged);
    QSignalSpy fanModesSpy(climate, &uc::ui::entity::Climate::fanModesChanged);

    uc::core::Entity change;
    change.id = entity.id;
    change.type = entity.type;
    change.optionsProvided = true;
    change.options = QVariantMap({{QStringLiteral("temperature_unit"), QStringLiteral("FAHRENHEIT")},
                                  {QStringLiteral("min_temperature"), 60},
                                  {QStringLiteral("max_temperature"), 80},
                                  {QStringLiteral("target_temperature_step"), 2},
                                  {QStringLiteral("fan_modes"), QStringList({QStringLiteral("AUTO")})}});
    controller.onEntityChanged(entity.id, change);

    QCOMPARE(climate->getTemperatureLabel(), QStringLiteral("°F"));
    QCOMPARE(climate->getMinTemperature(), 60.0f);
    QCOMPARE(climate->getMaxTemperature(), 80.0f);
    QCOMPARE(climate->getTargetTemperatureStep(), 2.0f);
    QCOMPARE(climate->getModel().size(), 11);
    QCOMPARE(climate->getFanModes(), QStringList({QStringLiteral("AUTO")}));
    QVERIFY(climate->getStateInfo().contains(QStringLiteral("°F")));
    QCOMPARE(modelSpy.count(), 1);
    QCOMPARE(fanModesSpy.count(), 1);

    // the options are complete: without them the entity follows the unit system of the Remote again
    change.options = QVariantMap();
    controller.onEntityChanged(entity.id, change);
    QCOMPARE(climate->getTemperatureLabel(), QStringLiteral("°C"));
    QCOMPARE(climate->getFanModes(), QStringList());
}

void testEntityController::entityChange_mediaPlayerOptions_areApplied() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    // the command of this test fails without a core and is reported in a notification
    uc::ui::Notification notification;

    uc::core::Entity entity = makeEntity(QStringLiteral("media_player.amp"));
    entity.type = QStringLiteral("Media_player");
    controller.onEntityAdded(entity);

    auto player = qobject_cast<uc::ui::entity::MediaPlayer*>(controller.get(entity.id));
    QVERIFY(player);
    QCOMPARE(player->getVolumeSteps(), 100);

    // a simple command the entity does not list is not sent
    QSignalSpy commandSpy(player, &uc::ui::entity::Base::command);
    player->sendSimpleCommand(QStringLiteral("MODE_GAME"));
    QCOMPARE(commandSpy.count(), 0);

    QSignalSpy stepsSpy(player, &uc::ui::entity::MediaPlayer::volumeStepsChanged);

    uc::core::Entity change;
    change.id = entity.id;
    change.type = entity.type;
    change.optionsProvided = true;
    change.options = QVariantMap({{QStringLiteral("volume_steps"), 50},
                                  {QStringLiteral("simple_commands"), QStringList({QStringLiteral("MODE_GAME")})}});
    controller.onEntityChanged(entity.id, change);

    QCOMPARE(player->getVolumeSteps(), 50);
    QCOMPARE(stepsSpy.count(), 1);
    player->sendSimpleCommand(QStringLiteral("MODE_GAME"));
    QCOMPARE(commandSpy.count(), 1);
}

/**
 * Most change events carry attributes only. They must not reset the options to their defaults.
 */
void testEntityController::entityChange_withoutOptions_keepsTheOptions() {
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    uc::core::Entity entity = makeEntity(QStringLiteral("climate.living_room"));
    entity.type = QStringLiteral("Climate");
    entity.options = QVariantMap({{QStringLiteral("temperature_unit"), QStringLiteral("FAHRENHEIT")}});
    controller.onEntityAdded(entity);

    auto climate = qobject_cast<uc::ui::entity::Climate*>(controller.get(entity.id));
    QVERIFY(climate);

    uc::core::Entity change;
    change.id = entity.id;
    change.type = entity.type;
    change.attributes = QVariantMap({{QStringLiteral("current_temperature"), 70}});
    controller.onEntityChanged(entity.id, change);

    QCOMPARE(climate->getTemperatureLabel(), QStringLiteral("°F"));
}

void testEntityController::cancelTouchHolds_endsTheTouchHoldOfARemote() {
    // the commands fail without a core, and a failed command reports it
    uc::ui::Notification     notification;
    uc::core::Api            api(kTestUrl);
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);

    uc::core::Entity entity;
    entity.id = QStringLiteral("uc.main.tv");
    entity.type = QStringLiteral("Remote");
    entity.name = QVariantMap({{QStringLiteral("en"), QStringLiteral("TV")}});
    entity.integrationId = QStringLiteral("uc.main");
    // a light entity on the side: the cancel only touches remotes
    controller.onEntityAdded(makeEntity(QStringLiteral("light.side")));
    controller.onEntityAdded(entity);

    auto remote = qobject_cast<uc::ui::entity::Remote*>(controller.get(entity.id));
    QVERIFY(remote);
    QSignalSpy commands(remote, &uc::ui::entity::Remote::heldCommand);
    QSignalSpy holds(remote, &uc::ui::entity::Remote::touchHoldStarted);

    remote->touchPressed(QStringLiteral("touch:0:0"), QStringLiteral("VOLUME_UP"), QVariantMap());
    QVERIFY(holds.wait(uc::ui::entity::Remote::kTouchHoldDelayMs + 1000));

    // touch input gets blocked: the page button never sees its release
    controller.cancelTouchHolds();
    QCOMPARE(commands.last().at(1).toString(), QStringLiteral("remote.stop_send"));

    const int sent = commands.count();
    QTest::qWait(uc::ui::entity::Remote::kTouchRepeatPeriodMs * 3);
    QCOMPARE(commands.count(), sent);
    // the release that arrives later must not send a tap
    QCOMPARE(remote->touchReleased(QStringLiteral("touch:0:0")), true);
}

/**
 * The repeats and the stop of a held button are sent while the previous one is still pending. A command the user
 * configured is an ordinary command, also with a repeat count: the second one of a double tap is dropped.
 */
void testEntityController::heldPress_isNeverADuplicate() {
    FakeCore                 core;
    uc::core::Api            api(core.url());
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);
    QSignalSpy               connected(&api, &uc::core::Api::connected);
    QTRY_COMPARE(connected.count(), 1);

    uc::core::Entity entity = makeEntity(QStringLiteral("uc.main.tv"));
    entity.type = QStringLiteral("Remote");
    entity.integrationId = QStringLiteral("uc.main");
    entity.attributes.insert(QStringLiteral("state"), QStringLiteral("ON"));
    controller.onEntityAdded(entity);
    auto* remote = qobject_cast<uc::ui::entity::Remote*>(controller.get(entity.id));
    QVERIFY(remote);

    const QString     button = QStringLiteral("VOLUME_UP");
    const QString     send = QStringLiteral("remote.send");
    const QVariantMap configured{{QStringLiteral("command"), QStringLiteral("VOL+")}, {QStringLiteral("repeat"), 10}};

    remote->pageButtonTapped(send, configured);
    remote->pageButtonTapped(send, configured);

    remote->mappedButtonPressed(button, QStringLiteral("VOL+"), QVariantMap(), false);
    remote->mappedButtonRepeated(button);
    remote->mappedButtonRepeated(button);
    remote->mappedButtonReleased(button);

    QTRY_COMPARE(core.commands.size(), 4);
    QCOMPARE(core.commands.at(0).value("params").toMap().value("repeat").toInt(), 10);
    for (int i : {1, 2}) {
        QCOMPARE(core.commands.at(i).value("cmd_id").toString(), send);
        QCOMPARE(core.commands.at(i).value("params").toMap().value("press").toBool(), true);
    }
    QCOMPARE(core.commands.at(3).value("cmd_id").toString(), QStringLiteral("remote.stop_send"));
}

void testEntityController::heldPress_waitsForTheAnswerOfAMediaPlayer_data() {
    QTest::addColumn<bool>("pressAndHold");

    QTest::newRow("without press_and_hold") << false;
    QTest::newRow("with press_and_hold") << true;
}

/**
 * A media player without press_and_hold takes every repeat as one more press: a slow one must not get more than it
 * can handle and run on after the release. One with it needs every repeat, and the stop is sent to both.
 */
void testEntityController::heldPress_waitsForTheAnswerOfAMediaPlayer() {
    QFETCH(bool, pressAndHold);

    FakeCore                 core;
    uc::core::Api            api(core.url());
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);
    QSignalSpy               connected(&api, &uc::core::Api::connected);
    QTRY_COMPARE(connected.count(), 1);

    uc::core::Entity entity = makeEntity(QStringLiteral("hass.main.tv"));
    entity.type = QStringLiteral("Media_player");
    entity.integrationId = QStringLiteral("hass.main");
    entity.attributes.insert(QStringLiteral("state"), QStringLiteral("ON"));
    entity.features = QStringList{QStringLiteral("volume_up_down")};
    if (pressAndHold) {
        entity.features.append(QStringLiteral("press_and_hold"));
    }
    controller.onEntityAdded(entity);
    auto* player = qobject_cast<uc::ui::entity::MediaPlayer*>(controller.get(entity.id));
    QVERIFY(player);
    QSignalSpy answered(player, &uc::ui::entity::Base::commandResult);

    const QString button = QStringLiteral("VOLUME_UP");
    const QString volumeUp = QStringLiteral("media_player.volume_up");
    const auto    sent = [&core] {
        QStringList ids;
        for (const QVariantMap& command : core.commands) {
            ids.append(command.value("cmd_id").toString());
        }
        return ids;
    };

    // a tap is unanswered when the hold starts
    player->mappedButtonPressed(button, volumeUp, QVariantMap(), false);
    player->mappedButtonReleased(button);
    player->mappedButtonPressed(button, volumeUp, QVariantMap(), false);
    player->mappedButtonRepeated(button);
    QTRY_COMPARE(core.commands.size(), pressAndHold ? 2 : 1);
    core.answerCommands();
    QTRY_COMPARE(answered.count(), pressAndHold ? 2 : 1);

    // answered: the next repeat goes out, the one after it waits again
    player->mappedButtonRepeated(button);
    player->mappedButtonRepeated(button);
    player->mappedButtonReleased(button);

    QStringList expected{volumeUp, volumeUp};
    if (pressAndHold) {
        expected << volumeUp << volumeUp;
    }
    expected << QStringLiteral("media_player.stop_send");
    QTRY_COMPARE(core.commands.size(), expected.size());
    QTest::qWait(50);
    QCOMPARE(sent(), expected);
}

void testEntityController::loadFeatures_requestsUnknownFeaturesOnce() {
    FakeCore                 core;
    uc::core::Api            api(core.url());
    uc::ui::EntityController controller(&api, QStringLiteral("en"), uc::Config::UnitSystems::Metric, 0);
    QSignalSpy               connected(&api, &uc::core::Api::connected);
    QTRY_COMPARE(connected.count(), 1);

    uc::core::Entity entity = makeEntity(QStringLiteral("hass.main.tv"));
    entity.type = QStringLiteral("Remote");
    entity.integrationId = QStringLiteral("hass.main");
    controller.onEntityAdded(entity);
    auto* remote = qobject_cast<uc::ui::entity::Remote*>(controller.get(entity.id));
    QVERIFY(remote);
    QCOMPARE(remote->featuresLoaded(), false);

    controller.loadFeatures(entity.id);
    controller.loadFeatures(entity.id);
    QTRY_VERIFY(remote->featuresLoaded());
    controller.loadFeatures(entity.id);
    QTest::qWait(50);
    QCOMPARE(core.entityRequests.count(entity.id), 1);
}

QTEST_GUILESS_MAIN(testEntityController)

#include "test_entity_controller.moc"

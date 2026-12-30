// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

// Settings > Sound & Haptic: the page as the settings menu loads it (qrc:/settings/settings/Sound.qml) with the real
// Config on a core on a local WebSocket. The sound settings follow the core, a change sends only that setting, and a
// core without the speech and web page volumes gets the sound effects settings together, as before, and shows no slider
// for them. The web page volume also needs a web view library that has one.

#include <QPointer>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QWebSocket>
#include <QWebSocketServer>
#include <QtTest>

#include "config/config.h"
#include "core/core.h"
#include "hardware/hardwareModel.h"
#include "ui/colors.h"
#include "ui/fonts.h"
#include "ui/iconFont.h"
#include "ui/inputController.h"
#include "ui/notification.h"
#include "ui/resources.h"

using uc::Config;
using uc::ui::Colors;
using uc::ui::Fonts;
using uc::ui::InputController;

namespace {

const QVariantMap kOlderCore{{"enabled", true}, {"volume", 50}};
const QVariantMap kCore{{"enabled", true}, {"volume", 50}, {"speech_volume", 60}, {"webview_volume", 70}};

/**
 * A core on a local WebSocket: authenticates the UI, records every set_sound_cfg request, accepts it or refuses it
 * with `refuse`, and reports sound settings with a configuration_change event. It answers nothing else.
 */
class FakeCore {
 public:
    FakeCore() {
        QObject::connect(&m_server, &QWebSocketServer::newConnection, [this] {
            m_socket = m_server.nextPendingConnection();
            QObject::connect(m_socket.data(), &QWebSocket::textMessageReceived,
                             [this](const QString& message) { onMessage(message); });
            m_socket->sendTextMessage(QStringLiteral(R"({"kind": "event", "msg": "auth_required", "msg_data": {}})"));
        });
        m_server.listen(QHostAddress::LocalHost);
    }

    QString url() const { return QStringLiteral("ws://127.0.0.1:%1/ws").arg(m_server.serverPort()); }

    void reportSound(const QVariantMap& sound) {
        sendJson({{"kind", "event"},
                  {"msg", "configuration_change"},
                  {"msg_data", QVariantMap{{"new_state", QVariantMap{{"sound", sound}}}}}});
    }

    // the msg_data of each set_sound_cfg, in order
    QList<QVariantMap> updates;
    bool               refuse = false;

 private:
    void sendJson(const QVariantMap& map) {
        m_socket->sendTextMessage(QString::fromUtf8(QJsonDocument::fromVariant(map).toJson()));
    }

    void onMessage(const QString& message) {
        const QVariantMap request = QJsonDocument::fromJson(message.toUtf8()).toVariant().toMap();
        const QString     msg = request.value("msg").toString();
        const QVariant    id = request.value("id");
        if (msg == QLatin1String("auth")) {
            sendJson({{"kind", "resp"}, {"req_id", id}, {"code", 200}, {"msg", "authentication"}});
        } else if (msg == QLatin1String("set_sound_cfg")) {
            updates.append(request.value("msg_data").toMap());
            if (refuse) {
                sendJson({{"kind", "resp"},
                          {"req_id", id},
                          {"code", 400},
                          {"msg", "result"},
                          {"msg_data", QVariantMap{{"code", "BAD_REQUEST"}, {"message", "Invalid volume"}}}});
            } else {
                sendJson({{"kind", "resp"}, {"req_id", id}, {"code", 200}, {"msg", "sound_cfg"}});
            }
        }
    }

    QWebSocketServer     m_server{QStringLiteral("core"), QWebSocketServer::NonSecureMode};
    QPointer<QWebSocket> m_socket;
};

// The `ui` context property as far as the page and its components use it (uiController.h).
class UiStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject* inputController READ inputController CONSTANT)
    Q_PROPERTY(int cornerRadiusSmall READ cornerRadius CONSTANT)
    Q_PROPERTY(int cornerRadiusLarge READ cornerRadius CONSTANT)
    Q_PROPERTY(bool keyNavigationActive READ keyNavigationActive CONSTANT)
    Q_PROPERTY(int width READ width CONSTANT)

 public:
    UiStub() : m_input(uc::hw::HardwareModel::DEV) {}

    QObject*         inputController() { return &m_input; }
    int              cornerRadius() const { return 10; }
    bool             keyNavigationActive() const { return true; }
    int              width() const { return 480; }
    InputController* input() { return &m_input; }

 private:
    InputController m_input;
};

class HapticStub : public QObject {
    Q_OBJECT
 public:
    enum Effects { Click = 0, Buzz = 1, Error = 2, Bump = 3 };
    Q_ENUM(Effects)

    Q_INVOKABLE void play(Effects) {}
};

class SoundEffectsStub : public QObject {
    Q_OBJECT
 public:
    enum SoundEffect { Click, ClickLow, Confirm, Error, BatteryCharge };
    Q_ENUM(SoundEffect)

    Q_INVOKABLE void play(SoundEffect) { played++; }

    static int played;
};
int SoundEffectsStub::played = 0;

// WebViewController as far as the page uses it
class WebViewControllerStub : public QObject {
    Q_OBJECT
 public:
    Q_INVOKABLE bool canSetPageVolume() const { return pageVolume; }

    static bool pageVolume;
};
bool WebViewControllerStub::pageVolume = true;

}  // namespace

class testSoundSettings : public QObject {
    Q_OBJECT

 private slots:
    void initTestCase();
    void init();
    void cleanup();

    void soundCfg_isParsed();
    void aChangeSendsOnlyThatSetting();
    void anOlderCoreGetsTheSoundEffectsSettingsTogether();
    void aRefusedVolumeKeepsTheSettingAndTellsWhy();
    void pageShowsTheVolumesTheCoreReports();
    void webPageVolumeNeedsALibraryWithAPageVolume();
    void dpadPassesOverHiddenSliders();
    void aSliderSendsItsVolumeAndPlaysNoSound();

 private:
    void        showPage();
    void        report(const QVariantMap& sound);
    QQuickItem* item(const char* name) const { return page->findChild<QQuickItem*>(name); }

    // the token the UI authenticates with (UC_TOKEN_PATH)
    QTemporaryFile                       token;
    QScopedPointer<FakeCore>             core;
    QScopedPointer<uc::ui::Notification> notification;
    QScopedPointer<uc::core::Api>        api;
    QScopedPointer<Config>               config;
    QScopedPointer<UiStub>               ui;
    QScopedPointer<uc::ui::Resources>    resource;
    QScopedPointer<QQuickView>           view;
    Colors                               colors;
    Fonts                                fonts;
    QQuickItem*                          page = nullptr;
};

void testSoundSettings::initTestCase() {
    QVERIFY(token.open());
    token.write("token");
    token.flush();
    qputenv("UC_TOKEN_PATH", QFile::encodeName(token.fileName()));
}

void testSoundSettings::init() {
    core.reset(new FakeCore);
    notification.reset(new uc::ui::Notification);
    api.reset(new uc::core::Api(core->url()));
    QSignalSpy connected(api.data(), &uc::core::Api::connected);
    config.reset(new Config(api.data()));
    QTRY_COMPARE(connected.count(), 1);
    ui.reset(new UiStub);
    const QString iconFamily = uc::ui::IconFont::load(QString()).family;
    fonts.setIconFamily(iconFamily);
    resource.reset(new uc::ui::Resources(QString(), QString()));
    resource->setIconFont(iconFamily);
    SoundEffectsStub::played = 0;
    WebViewControllerStub::pageVolume = true;
}

void testSoundSettings::cleanup() {
    page = nullptr;
    view.reset();
    resource.reset();
    ui.reset();
    config.reset();
    api.reset();
    notification.reset();
    core.reset();
}

void testSoundSettings::report(const QVariantMap& sound) {
    QSignalSpy changed(api.data(), &uc::core::Api::cfgSoundChanged);
    core->reportSound(sound);
    QTRY_COMPARE(changed.count(), 1);
}

void testSoundSettings::showPage() {
    view.reset(new QQuickView);
    view->rootContext()->setContextProperty("ui", ui.data());
    view->rootContext()->setContextProperty("colors", &colors);
    view->rootContext()->setContextProperty("fonts", &fonts);
    view->rootContext()->setContextProperty("resource", resource.data());
    view->setResizeMode(QQuickView::SizeRootObjectToView);
    view->resize(480, 850);
    view->setSource(QUrl("qrc:/test/SoundSettingsHost.qml"));
    QCOMPARE(view->status(), QQuickView::Ready);
    view->show();
    QVERIFY(QTest::qWaitForWindowExposed(view.data()));
    page = view->rootObject()->findChild<QQuickItem*>("page");
    QVERIFY(page);
    ui->input()->setSource(view.data());
    ui->input()->takeControl(page);
    QTRY_VERIFY(item("soundEffectsSwitch")->hasActiveFocus());
}

void testSoundSettings::soundCfg_isParsed() {
    using uc::core::Api;
    const uc::core::cfgSound cfg = Api::parseSoundCfg(kCore);
    QVERIFY(cfg.enabled);
    QCOMPARE(cfg.volume, 50);
    QCOMPARE(cfg.speechVolume, 60);
    QCOMPARE(cfg.webviewVolume, 70);
    QCOMPARE(Api::parseSoundCfg({{"speech_volume", 0}}).speechVolume, 0);
    QCOMPARE(Api::parseSoundCfg({{"speech_volume", 180}}).speechVolume, 100);

    // not reported: no setting, and the core's default to play at
    QCOMPARE(Api::parseSoundCfg(kOlderCore).speechVolume, -1);
    QCOMPARE(Api::parseSoundCfg(kOlderCore).webviewVolume, -1);
    QVERIFY(!config->isSpeechVolumeSupported());
    QCOMPARE(config->getSpeechVolume(), 80);
    QVERIFY(!config->isWebviewVolumeSupported());
    QCOMPARE(config->getWebviewVolume(), 80);
    report(kCore);
    QVERIFY(config->isSpeechVolumeSupported());
    QCOMPARE(config->getSpeechVolume(), 60);
    QVERIFY(config->isWebviewVolumeSupported());
    QCOMPARE(config->getWebviewVolume(), 70);
}

void testSoundSettings::aChangeSendsOnlyThatSetting() {
    report(kCore);
    config->setSpeechVolume(60);  // unchanged: nothing to send
    config->setSpeechVolume(40);
    // the setting follows the core's answer
    QCOMPARE(config->getSpeechVolume(), 60);
    QTRY_COMPARE(config->getSpeechVolume(), 40);
    config->setWebviewVolume(0);
    QTRY_COMPARE(config->getWebviewVolume(), 0);
    config->setSoundVolume(30);
    QTRY_COMPARE(config->getSoundVolume(), 30);
    config->setSoundEnabled(false);
    QTRY_VERIFY(!config->getSoundEnabled());
    QCOMPARE(
        core->updates,
        (QList<QVariantMap>{{{"speech_volume", 40}}, {{"webview_volume", 0}}, {{"volume", 30}}, {{"enabled", false}}}));
}

void testSoundSettings::anOlderCoreGetsTheSoundEffectsSettingsTogether() {
    report(kOlderCore);
    config->setSpeechVolume(40);  // no such settings
    config->setWebviewVolume(40);
    config->setSoundVolume(30);
    QTRY_COMPARE(config->getSoundVolume(), 30);
    config->setSoundEnabled(false);
    QTRY_VERIFY(!config->getSoundEnabled());
    QCOMPARE(core->updates,
             (QList<QVariantMap>{{{"enabled", true}, {"volume", 30}}, {{"enabled", false}, {"volume", 30}}}));
}

void testSoundSettings::aRefusedVolumeKeepsTheSettingAndTellsWhy() {
    report(kCore);
    showPage();
    core->refuse = true;
    QSignalSpy  notifications(notification.data(), &uc::ui::Notification::notificationCreated);
    QQuickItem* slider = item("speechVolumeSlider");
    slider->setProperty("value", 20);
    QVERIFY(QMetaObject::invokeMethod(slider, "userInteractionEnded"));
    QTRY_COMPARE(notifications.count(), 1);
    QCOMPARE(notifications.first().at(0).toString(), QStringLiteral("Error setting sound volume: Invalid volume"));
    QCOMPARE(config->getSpeechVolume(), 60);
    // the slider is back at the setting
    QCOMPARE(slider->property("value").toInt(), 60);
}

void testSoundSettings::pageShowsTheVolumesTheCoreReports() {
    report(kOlderCore);
    showPage();
    QVERIFY(item("soundEffectsVolumeSlider")->isVisible());
    QVERIFY(!item("speechVolumeSlider")->isVisible());
    QVERIFY(!item("webPageVolumeSlider")->isVisible());
    const qreal hapticY = item("buttonBacklightSwitch")->mapToScene(QPointF()).y();

    // the row takes its room between the neighbours only while it shows
    report(kCore);
    QVERIFY(item("speechVolumeSlider")->isVisible());
    QCOMPARE(item("speechVolumeSlider")->property("value").toInt(), 60);
    QVERIFY(item("webPageVolumeSlider")->isVisible());
    QCOMPARE(item("webPageVolumeSlider")->property("value").toInt(), 70);
    QTRY_VERIFY(item("buttonBacklightSwitch")->mapToScene(QPointF()).y() > hapticY);

    // changed in the web configurator
    QVariantMap changed = kCore;
    changed["speech_volume"] = 20;
    changed["webview_volume"] = 0;
    report(changed);
    QCOMPARE(item("speechVolumeSlider")->property("value").toInt(), 20);
    QCOMPARE(item("webPageVolumeSlider")->property("value").toInt(), 0);
    QVERIFY(core->updates.isEmpty());
}

void testSoundSettings::webPageVolumeNeedsALibraryWithAPageVolume() {
    WebViewControllerStub::pageVolume = false;
    report(kCore);
    showPage();
    QVERIFY(item("speechVolumeSlider")->isVisible());
    QVERIFY(!item("webPageVolumeSlider")->isVisible());
}

void testSoundSettings::dpadPassesOverHiddenSliders() {
    showPage();
    const auto walk = [this](const QList<const char*>& names) {
        for (int i = 1; i < names.size(); ++i) {
            QTest::keyClick(view.data(), Qt::Key_Down);
            QTRY_VERIFY2(item(names.at(i))->hasActiveFocus(), names.at(i));
        }
        for (int i = names.size() - 2; i >= 0; --i) {
            QTest::keyClick(view.data(), Qt::Key_Up);
            QTRY_VERIFY2(item(names.at(i))->hasActiveFocus(), names.at(i));
        }
    };
    report(kOlderCore);
    walk({"soundEffectsSwitch", "soundEffectsVolumeSlider", "buttonBacklightSwitch"});
    report(kCore);
    walk({"soundEffectsSwitch", "soundEffectsVolumeSlider", "speechVolumeSlider", "webPageVolumeSlider",
          "buttonBacklightSwitch"});
}

void testSoundSettings::aSliderSendsItsVolumeAndPlaysNoSound() {
    report(kCore);
    showPage();
    item("speechVolumeSlider")->forceActiveFocus();
    QTest::keyClick(view.data(), Qt::Key_Left);
    QTRY_COMPARE(config->getSpeechVolume(), 59);
    item("webPageVolumeSlider")->forceActiveFocus();
    QTest::keyClick(view.data(), Qt::Key_Right);
    QTRY_COMPARE(config->getWebviewVolume(), 71);
    QCOMPARE(core->updates, (QList<QVariantMap>{{{"speech_volume", 59}}, {{"webview_volume", 71}}}));
    QCOMPARE(SoundEffectsStub::played, 0);
}

int main(int argc, char* argv[]) {
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
    }
    if (qEnvironmentVariableIsEmpty("QT_QUICK_BACKEND")) {
        qputenv("QT_QUICK_BACKEND", QByteArray("software"));
    }
    // Config keeps its local settings there
    QTemporaryDir configHome;
    qputenv("UC_CONFIG_HOME", configHome.path().toLocal8Bit());
    QGuiApplication app(argc, argv);
    app.setAttribute(Qt::AA_Use96Dpi, true);

    qmlRegisterSingletonType<HapticStub>("Haptic", 1, 0, "Haptic",
                                         [](QQmlEngine*, QJSEngine*) -> QObject* { return new HapticStub; });
    qmlRegisterSingletonType<SoundEffectsStub>(
        "SoundEffects", 1, 0, "SoundEffects", [](QQmlEngine*, QJSEngine*) -> QObject* { return new SoundEffectsStub; });

    qmlRegisterSingletonType<WebViewControllerStub>(
        "WebView.Controller", 1, 0, "WebViewController",
        [](QQmlEngine*, QJSEngine*) -> QObject* { return new WebViewControllerStub; });

    testSoundSettings test;
    QTEST_SET_MAIN_SOURCE_PATH
    return QTest::qExec(&test, argc, argv);
}

#include "test_sound_settings.moc"

// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

// The fullscreen video stream (entities/video_stream/deviceclass/Video_stream.qml) and the widget of an activity page
// (VideoStreamWidget.qml), both with VideoStreamPage.qml, of a real entity::VideoStream, with the real InputController
// and a fake libucvideo.

#include <QJsonDocument>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QSignalSpy>
#include <QtTest>

#include "fake_ucvideo.h"
#include "ui/colors.h"
#include "ui/entity/videoStream.h"
#include "ui/fonts.h"
#include "ui/inputController.h"

using uc::ui::entity::VideoStream;
using uc::video::VideoItem;
using uc::video::VideoSource;

namespace {

// the `ui` and `resource` context properties, as far as the screen and its components use them
class UiStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject* inputController READ inputController CONSTANT)
    Q_PROPERTY(int cornerRadiusSmall MEMBER m_radius CONSTANT)
    Q_PROPERTY(int cornerRadiusLarge MEMBER m_radius CONSTANT)
    Q_PROPERTY(int unavailableMarkSize MEMBER m_radius CONSTANT)
    Q_PROPERTY(bool keyNavigationActive MEMBER m_yes CONSTANT)
    Q_PROPERTY(bool videoAvailable MEMBER m_yes CONSTANT)

 public:
    QObject*         inputController() { return &input; }
    Q_INVOKABLE QString getIcon(const QString&, const QString&) { return QString(); }

    uc::ui::InputController input{uc::hw::HardwareModel::DEV};

 private:
    int  m_radius = 10;
    bool m_yes = true;
};

class HapticStub : public QObject {
    Q_OBJECT
 public:
    enum Effects { Click };
    Q_ENUM(Effects)
    Q_INVOKABLE void play(int) {}
};

class EntityControllerStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool resumePending MEMBER m_no CONSTANT)

 public:
    Q_INVOKABLE void     refreshEntity(const QString&) {}
    Q_INVOKABLE void     endHeldButtons() {}
    Q_INVOKABLE QObject* get(const QString&) { return entity; }

    QObject* entity = nullptr;

 private:
    bool m_no = false;
};

class PowerStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool windowShown MEMBER windowShown NOTIFY windowShownChanged)

 public:
    Q_INVOKABLE void keepDisplayOn() { ++keptOn; }

    bool windowShown = true;
    int  keptOn = 0;

 signals:
    void windowShownChanged();
};

class WebViewControllerStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString fullscreenEntityId MEMBER fullscreenEntityId NOTIFY fullscreenEntityIdChanged)

 public:
    Q_INVOKABLE void requestVideoSource(const QString&) { ++requests; }

    QString fullscreenEntityId;
    int     requests = 0;

 signals:
    void fullscreenEntityIdChanged();
    void closeRequested(QString entityId);
    void videoSourceReceived(QString entityId, uc::video::VideoSource source);
    void videoSourceFailed(QString entityId, int code, QString errorCode);
};

const QString kId = QStringLiteral("cam.main.1");

VideoSource address(const char* url) {
    return VideoStream::sourceOf({{QStringLiteral("url"), QString::fromLatin1(url)}});
}

// main.qml as far as the screen uses it: an activity screen below, and the main screen's page header
const char* const kHost = R"(
    import QtQuick 2.15
    import "qrc:/components" as Components
    Item {
        id: host
        property var presses: []
        property int opens: 0
        function openWebView(entityId) { host.opens++; }
        QtObject { id: containerMain; property Item item: mainScreen }
        Item {
            id: mainScreen
            property Item currentPage: Item {
                function headerButtonConfig() {
                    return { "PLAY": { "pressed": function() { host.presses.push("header PLAY"); } } };
                }
            }
        }
        Item {
            id: activity
            property alias buttonNavigation: navigation
            Components.ButtonNavigation {
                id: navigation
                overrideConfig: ({ "PLAY": { "pressed": function() { host.presses.push("activity PLAY"); } },
                                   "BACK": { "pressed": function() { host.presses.push("activity BACK"); } } })
            }
        }
        Loader { id: loader; anchors.fill: parent }
        function load(file, properties, onActivity) {
            if (onActivity) properties["underlyingScreen"] = activity;
            loader.setSource("qrc:/components/" + file, properties);
            return loader.item;
        }
    }
)";

// one object for the engines of all tests
template <typename T>
void registerSingleton(const char* uri, const char* name, T* object) {
    QQmlEngine::setObjectOwnership(object, QQmlEngine::CppOwnership);
    qmlRegisterSingletonType<T>(uri, 1, 0, name, [object](QQmlEngine*, QJSEngine*) -> QObject* { return object; });
}

}  // namespace

class testVideoScreen : public QObject {
    Q_OBJECT

 public:
    HapticStub            haptic;
    EntityControllerStub  entityController;
    WebViewControllerStub controller;
    PowerStub             power;
    QObject               integrationController;

 private slots:
    void init();
    void cleanup();

    void playsAndTriesAgain();
    void addressOnDemand();
    void stillPictureWithAnAddressOnDemand();
    void integrationWithoutAnAddress_data();
    void integrationWithoutAnAddress();
    void displayOffEndsTheStream();
    void durationClosesUnlessThereIsInput();
    void tryAgainIsInput();
    void keepsTheDisplayOnAfterInput();
    void buttons();
    void controlsAndLandscape();
    void widget();

 private:
    void        createEntity(const char* options);
    QQuickItem* load(const char* file, const QVariantMap& properties, bool onActivity = false);
    void        openScreen(const char* options, int duration = 0, bool onActivity = false);
    void        press(Qt::Key key);
    // the message of the failure, empty without one
    QString      message() const;
    QStringList  presses() const { return m_view->rootObject()->property("presses").toStringList(); }
    QQuickItem*  part(const char* name) const { return m_screen->findChild<QQuickItem*>(name); }

    QScopedPointer<UiStub>      m_ui;
    uc::ui::Colors              m_colors;
    uc::ui::Fonts               m_fonts;
    QScopedPointer<QQuickView>  m_view;
    QScopedPointer<VideoStream> m_entity;
    QQuickItem*                 m_screen = nullptr;
};

void testVideoScreen::init() {
    fake::s = fake::State();
    VideoItem::setFunctionsForTest(fake::functions());
    controller.requests = 0;
    controller.fullscreenEntityId.clear();
    power.windowShown = true;
    power.keptOn = 0;

    m_ui.reset(new UiStub);
    m_view.reset(new QQuickView);
    m_view->rootContext()->setContextProperty("ui", m_ui.data());
    m_view->rootContext()->setContextProperty("resource", m_ui.data());
    m_view->rootContext()->setContextProperty("colors", &m_colors);
    m_view->rootContext()->setContextProperty("fonts", &m_fonts);
    m_view->setResizeMode(QQuickView::SizeRootObjectToView);
    m_view->resize(480, 850);
    QQmlComponent component(m_view->engine());
    component.setData(kHost, QUrl());
    QObject* host = component.create(m_view->rootContext());
    QVERIFY2(host, qPrintable(component.errorString()));
    m_view->setContent(QUrl(), nullptr, host);
    m_view->show();
    QVERIFY(QTest::qWaitForWindowExposed(m_view.data()));
    m_ui->input.setSource(m_view.data());
}

void testVideoScreen::cleanup() {
    m_view.reset();
    m_entity.reset();
    m_ui.reset();
}

QQuickItem* testVideoScreen::load(const char* file, const QVariantMap& properties, bool onActivity) {
    QVariant item;
    QMetaObject::invokeMethod(m_view->rootObject(), "load", Q_RETURN_ARG(QVariant, item),
                              Q_ARG(QVariant, QString::fromLatin1(file)), Q_ARG(QVariant, properties),
                              Q_ARG(QVariant, onActivity));
    return qobject_cast<QQuickItem*>(item.value<QObject*>());
}

void testVideoScreen::createEntity(const char* options) {
    m_entity.reset(new VideoStream(kId, {{"en", "Door"}}, "en", QString(), QString(), true, {{"state", "ON"}},
                                   QJsonDocument::fromJson(options).toVariant().toMap(), "cam.main", nullptr));
    entityController.entity = m_entity.data();
}

void testVideoScreen::openScreen(const char* options, int duration, bool onActivity) {
    createEntity(options);
    QVariantMap properties{{"entityId", kId}, {"entityObj", QVariant::fromValue<QObject*>(m_entity.data())}};
    if (duration > 0) {
        properties["duration"] = duration;
    }
    m_screen = load("entities/video_stream/deviceclass/Video_stream.qml", properties, onActivity);
    if (m_screen) {
        QMetaObject::invokeMethod(m_screen, "open", Q_ARG(QVariant, true));
    }
}

void testVideoScreen::press(Qt::Key key) {
    // as the device delivers it: no text (QTest::keyClick() has none for these keys and aborts)
    for (QEvent::Type type : {QEvent::KeyPress, QEvent::KeyRelease}) {
        QKeyEvent event(type, key, Qt::NoModifier);
        QCoreApplication::sendEvent(m_view.data(), &event);
    }
}

QString testVideoScreen::message() const {
    auto* text = part("loadFailedText");
    return text->isVisible() ? text->property("text").toString() : QString();
}

void testVideoScreen::playsAndTriesAgain() {
    openScreen(R"({"url": "http://cam/live", "type": "mjpeg"})");
    QVERIFY(m_screen);
    QCOMPARE(controller.fullscreenEntityId, kId);
    QTRY_COMPARE(fake::s.opened, 1);
    QCOMPARE(fake::s.source.first(), QStringLiteral("http://cam/live"));
    QCOMPARE(controller.requests, 0);
    auto* spinner = part("loadSpinner");
    QTRY_VERIFY(spinner->isVisible());
    QVERIFY(!part("loadProgressText")->isVisible());

    fake::state(UC_VIDEO_STATE_PLAYING);
    QTRY_VERIFY(!spinner->isVisible());

    fake::state(UC_VIDEO_STATE_ERROR, UC_VIDEO_REASON_FORMAT);
    QTRY_COMPARE(message(), QStringLiteral("This stream format isn't supported yet"));
    press(Qt::Key_Return);
    QTRY_COMPARE(fake::s.opened, 2);
    QVERIFY(message().isEmpty());

    // other options of the address connect again
    m_entity->updateOptions(QVariantMap{{"url", "http://cam/other"}});
    QTRY_COMPARE(fake::s.opened, 3);
    QCOMPARE(fake::s.source.first(), QStringLiteral("http://cam/other"));

    emit controller.closeRequested(QStringLiteral("cam.main.2"));
    QCOMPARE(m_screen->state(), QStringLiteral("open"));
    QSignalSpy closed(m_screen, SIGNAL(closed()));
    emit controller.closeRequested(kId);
    QVERIFY(closed.count() > 0);
    QVERIFY(controller.fullscreenEntityId.isEmpty());
    QTRY_COMPARE(fake::s.closed, 3);
}

void testVideoScreen::addressOnDemand() {
    openScreen("{}");
    QVERIFY(m_screen);
    QTRY_COMPARE(controller.requests, 1);
    QVERIFY(part("loadSpinner")->isVisible());
    emit controller.videoSourceReceived(kId, address("http://cam/1"));
    QCOMPARE(fake::s.opened, 1);
    QCOMPARE(fake::s.source.first(), QStringLiteral("http://cam/1"));

    // an answer too many doesn't cut the stream
    emit controller.videoSourceReceived(kId, address("http://cam/other"));
    QCOMPARE(fake::s.opened, 1);

    // interrupted, or the address expired: the player ends, and after a pause a new address is asked for, once
    int requests = 1;
    for (const auto& end : {qMakePair(UC_VIDEO_STATE_RECONNECTING, UC_VIDEO_REASON_LOST),
                            qMakePair(UC_VIDEO_STATE_ERROR, UC_VIDEO_REASON_UNAUTHORIZED)}) {
        fake::state(UC_VIDEO_STATE_PLAYING);
        fake::state(end.first, end.second);
        QTRY_COMPARE(fake::s.closed, requests);
        QTest::qWait(500);
        QCOMPARE(controller.requests, requests);
        QVERIFY(message().isEmpty());
        QVERIFY(part("loadSpinner")->isVisible());
        ++requests;
        QTRY_COMPARE(controller.requests, requests);
        emit controller.videoSourceReceived(kId, address("http://cam/2"));
        QCOMPARE(fake::s.opened, requests);
        QCOMPARE(fake::s.source.first(), QStringLiteral("http://cam/2"));
    }

    // an address without any picture is not asked for again
    fake::state(UC_VIDEO_STATE_RECONNECTING, UC_VIDEO_REASON_LOST);
    fake::state(UC_VIDEO_STATE_ERROR, UC_VIDEO_REASON_UNAUTHORIZED);
    QTRY_COMPARE(message(), QStringLiteral("Wrong user name, password or token"));
    QTest::qWait(2200);
    QCOMPARE(controller.requests, requests);
}

void testVideoScreen::stillPictureWithAnAddressOnDemand() {
    openScreen(R"({"snapshot_url": "http://cam/still", "auth": {"type": "bearer", "token": "tok"}})");
    QVERIFY(m_screen);
    QTRY_COMPARE(controller.requests, 1);
    QCOMPARE(fake::s.opened, 1);
    QCOMPARE(fake::s.source.first(), QStringLiteral("http://cam/still"));
    QCOMPARE(fake::s.options.auth, static_cast<int>(UC_VIDEO_AUTH_BEARER));
}

void testVideoScreen::integrationWithoutAnAddress_data() {
    QTest::addColumn<int>("code");
    QTest::addColumn<QString>("errorCode");
    QTest::addColumn<QString>("text");
    QTest::newRow("offline") << 503 << "DEVICE_UNREACHABLE" << "The camera can't be reached";
    QTest::newRow("login") << 503 << "DEVICE_UNAUTHORIZED" << "Wrong user name, password or token";
    QTest::newRow("timeout") << 408 << "" << "The integration doesn't answer";
    QTest::newRow("still connecting") << 503 << "SERVICE_UNAVAILABLE" << "";
}

void testVideoScreen::integrationWithoutAnAddress() {
    QFETCH(int, code);
    QFETCH(QString, errorCode);
    QFETCH(QString, text);

    openScreen("{}");
    QVERIFY(m_screen);
    QTRY_COMPARE(controller.requests, 1);
    emit controller.videoSourceFailed(kId, code, errorCode);
    QCOMPARE(message(), text);
    if (!text.isEmpty()) {
        press(Qt::Key_Return);
    }
    QTRY_COMPARE(controller.requests, 2);
}

void testVideoScreen::displayOffEndsTheStream() {
    openScreen("{}");
    QVERIFY(m_screen);
    QTRY_COMPARE(controller.requests, 1);
    power.windowShown = false;
    emit power.windowShownChanged();
    QTest::qWait(50);
    // too late: nobody sees it
    emit controller.videoSourceReceived(kId, address("http://cam/1"));
    QCOMPARE(fake::s.opened, 0);

    power.windowShown = true;
    emit power.windowShownChanged();
    QTRY_COMPARE(controller.requests, 2);
    emit controller.videoSourceReceived(kId, address("http://cam/1"));
    QCOMPARE(fake::s.opened, 1);

    // and an unavailable camera has no player either
    m_entity->updateAttribute(QStringLiteral("State"), QStringLiteral("UNAVAILABLE"));
    QTRY_COMPARE(fake::s.closed, 1);
}

void testVideoScreen::durationClosesUnlessThereIsInput() {
    openScreen(R"({"url": "http://cam/live", "keep_awake": 0})", 1);
    QVERIFY(m_screen);
    QSignalSpy closed(m_screen, SIGNAL(closed()));
    // the display stays on also while the stream connects
    QTRY_COMPARE(power.keptOn, 1);
    QTRY_VERIFY(closed.count() > 0);

    openScreen(R"({"url": "http://cam/live", "keep_awake": 0})", 1);
    QVERIFY(m_screen);
    press(Qt::Key_Red);
    QTest::qWait(1300);
    QCOMPARE(m_screen->state(), QStringLiteral("open"));

    // `open` again starts the time again, and a touch cancels it too
    QMetaObject::invokeMethod(m_screen, "showEntity",
                              Q_ARG(QVariant, QVariant::fromValue<QObject*>(m_entity.data())), Q_ARG(QVariant, 1));
    QCOMPARE(m_screen->property("duration").toInt(), 1);
    QTest::mouseClick(m_view.data(), Qt::LeftButton, Qt::NoModifier, QPoint(240, 700));
    QCOMPARE(m_screen->property("duration").toInt(), 0);
    QTest::qWait(1300);
    QCOMPARE(m_screen->state(), QStringLiteral("open"));
}

void testVideoScreen::tryAgainIsInput() {
    openScreen(R"({"url": "http://cam/live"})", 30);
    QVERIFY(m_screen);
    QTRY_COMPARE(fake::s.opened, 1);
    QTRY_COMPARE(m_screen->y(), 0.0);
    fake::state(UC_VIDEO_STATE_ERROR, UC_VIDEO_REASON_UNREACHABLE);
    auto* button = part("loadFailedRetry");
    QTRY_VERIFY(button->isVisible());
    QTest::mouseClick(m_view.data(), Qt::LeftButton, Qt::NoModifier,
                      button->mapToScene(QPointF(button->width() / 2, button->height() / 2)).toPoint());
    QTRY_COMPARE(fake::s.opened, 2);
    QCOMPARE(m_screen->property("duration").toInt(), 0);
}

void testVideoScreen::keepsTheDisplayOnAfterInput() {
    openScreen(R"({"url": "http://cam/live", "keep_awake": 1})");
    QVERIFY(m_screen);
    QTRY_COMPARE(fake::s.opened, 1);
    // while the stream connects, plays and connects again, but not once it failed
    QTRY_COMPARE(power.keptOn, 1);
    fake::state(UC_VIDEO_STATE_PLAYING);
    QTest::qWait(1200);
    press(Qt::Key_Red);
    QTRY_COMPARE(power.keptOn, 2);
    fake::state(UC_VIDEO_STATE_RECONNECTING, UC_VIDEO_REASON_LOST);
    QTest::qWait(1200);
    press(Qt::Key_Red);
    QTRY_COMPARE(power.keptOn, 3);
    fake::state(UC_VIDEO_STATE_ERROR, UC_VIDEO_REASON_LOST);
    QTRY_VERIFY(!message().isEmpty());
    QTest::qWait(1200);
    press(Qt::Key_Red);
    QTest::qWait(50);
    QCOMPARE(power.keptOn, 3);
}

void testVideoScreen::buttons() {
    openScreen(R"({"url": "http://cam/live"})", 0, true);
    QVERIFY(m_screen);
    press(Qt::Key_MediaTogglePlayPause);
    QCOMPARE(presses(), QStringList{"activity PLAY"});
    QSignalSpy closed(m_screen, SIGNAL(closed()));
    press(Qt::Key_Exit);
    QVERIFY(closed.count() > 0);
    QVERIFY(!m_screen->property("closeToHome").toBool());
    QCOMPARE(presses().size(), 1);

    openScreen(R"({"url": "http://cam/live"})");
    QVERIFY(m_screen);
    press(Qt::Key_MediaTogglePlayPause);
    QCOMPARE(presses().last(), QStringLiteral("header PLAY"));
    press(Qt::Key_Home);
    QVERIFY(m_screen->property("closeToHome").toBool());
}

void testVideoScreen::controlsAndLandscape() {
    openScreen(R"({"url": "http://cam/live", "landscape": true})");
    QVERIFY(m_screen);
    auto* video = part("video");
    QVERIFY(video);
    QTRY_COMPARE(video->size(), QSizeF(850, 480));
    QVERIFY(!part("controls")->isVisible());
    QTRY_COMPARE(m_screen->y(), 0.0);
    QTest::mouseClick(m_view.data(), Qt::LeftButton, Qt::NoModifier, QPoint(240, 500));
    QVERIFY(part("controls")->isVisible());
    QTest::mouseClick(m_view.data(), Qt::LeftButton, Qt::NoModifier, QPoint(40, 40));
    QCOMPARE(video->size(), QSizeF(480, 850));
}

void testVideoScreen::widget() {
    const QVariantMap size{{"entityId", kId}, {"width", 240}, {"height", 140}};
    createEntity(R"({"url": "http://cam/live", "snapshot_url": "http://cam/still"})");
    QQuickItem* widget = load("VideoStreamWidget.qml", size);
    QVERIFY(widget);
    // the still picture while the live one connects
    QTRY_COMPARE(fake::s.opened, 2);
    QCOMPARE(fake::s.closed, 0);

    QTest::mouseClick(m_view.data(), Qt::LeftButton, Qt::NoModifier, QPoint(100, 100));
    QCOMPARE(m_view->rootObject()->property("opens").toInt(), 1);
    // the fullscreen video stream opens and closes, then another page is shown
    controller.fullscreenEntityId = kId;
    emit controller.fullscreenEntityIdChanged();
    // at once: the camera may allow one viewer only
    QCOMPARE(fake::s.closed, 2);
    QTRY_COMPARE(fake::s.freed, 2);
    controller.fullscreenEntityId.clear();
    emit controller.fullscreenEntityIdChanged();
    QTRY_COMPARE(fake::s.opened, 4);
    widget->setProperty("pageShown", false);
    QTRY_COMPARE(fake::s.freed, 4);

    // only the still picture, and nothing without one
    QVariantMap still = size;
    still["live"] = false;
    fake::s = fake::State();
    QVERIFY(load("VideoStreamWidget.qml", still));
    QTRY_COMPARE(fake::s.opened, 1);
    QCOMPARE(fake::s.source.first(), QStringLiteral("http://cam/still"));
    m_entity->updateOptions(QVariantMap{{"url", "http://cam/live"}});
    QTRY_COMPARE(fake::s.freed, 1);
    QCOMPARE(fake::s.opened, 1);
}

int main(int argc, char* argv[]) {
    qputenv("QT_QUICK_BACKEND", "software");
    QGuiApplication app(argc, argv);
    testVideoScreen test;

    VideoItem::registerQmlTypes();
    registerSingleton("Haptic", "Haptic", &test.haptic);
    registerSingleton("Power", "Power", &test.power);
    registerSingleton("Entity.Controller", "EntityController", &test.entityController);
    registerSingleton("Integration.Controller", "IntegrationController", &test.integrationController);
    registerSingleton("WebView.Controller", "WebViewController", &test.controller);

    QTEST_SET_MAIN_SOURCE_PATH
    return QTest::qExec(&test, argc, argv);
}

#include "test_video_screen.moc"

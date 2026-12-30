// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

// The controls of the real media widget (MediaComponent.qml) and the real media player screens (deviceclass/*.qml)
// with a real entity::MediaPlayer and stubs for the rest: they follow the features of the entity while they are shown.
// So does the search of the real media browser (MediaBrowser.qml).
//
// Regression: a player that gained or lost shuffle and repeat with the content it plays (an album, then a radio
// station) kept the buttons of the moment the widget or screen was created, until it was opened again.

#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlPropertyMap>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtTest>

#include "hardware/hardwareModel.h"
#include "ui/colors.h"
#include "ui/entity/entity.h"
#include "ui/entity/mediaPlayer.h"
#include "ui/fonts.h"
#include "ui/inputController.h"

using uc::ui::Colors;
using uc::ui::Fonts;
using uc::ui::InputController;
using uc::ui::entity::Base;
using uc::ui::entity::MediaPlayer;
using uc::ui::entity::MediaPlayerFeatures;
using uc::ui::entity::MediaPlayerRepeatMode;
using uc::ui::entity::MediaPlayerStates;

namespace {

const char kWidget[] = "qrc:/components/entities/activity/MediaComponent.qml";
const char kBrowser[] = "qrc:/components/entities/media_player/MediaBrowser.qml";

// The `ui` context property as far as the widget and the screens use it (uiController.h)
class UiStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject* inputController READ inputController CONSTANT)
    Q_PROPERTY(int cornerRadiusSmall READ cornerRadius CONSTANT)
    Q_PROPERTY(int cornerRadiusLarge READ cornerRadius CONSTANT)
    Q_PROPERTY(int unavailableMarkSize READ unavailableMarkSize CONSTANT)

 public:
    QObject* inputController() { return &m_input; }
    int      cornerRadius() const { return 10; }
    int      unavailableMarkSize() const { return 30; }

 private:
    InputController m_input{uc::hw::HardwareModel::DEV};
};

// `resource` (resources.h): no icon files
class ResourceStub : public QObject {
    Q_OBJECT
 public:
    Q_INVOKABLE QString getIcon(const QString&, const QString& = QString()) { return QString(); }
};

class HapticStub : public QObject {
    Q_OBJECT
 public:
    enum Effects { Click = 0, Buzz = 1, Error = 2, Bump = 3 };
    Q_ENUM(Effects)

    Q_INVOKABLE void play(int) {}
};

// `keyboard` (main.qml)
class KeyboardStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool active MEMBER m_active NOTIFY activeChanged)

 public:
    Q_INVOKABLE void show() {
        m_active = true;
        emit activeChanged();
        emit opened();
    }
    Q_INVOKABLE void hide() {
        if (m_active) {
            m_active = false;
            emit activeChanged();
            emit closed();
        }
    }
    bool active() const { return m_active; }

 signals:
    void activeChanged();
    void opened();
    void closed();

 private:
    bool m_active = false;
};

// `loading` (main.qml)
class LoadingStub : public QObject {
    Q_OBJECT
 public:
    Q_INVOKABLE void start() {}
    Q_INVOKABLE void stop() {}
};

// Entity.Controller: the widget gets its entity by the id
class EntityControllerStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool resumePending READ resumePending CONSTANT)

 public:
    bool                 resumePending() const { return false; }
    Q_INVOKABLE QObject* get(const QString&) { return s_entity; }
    Q_INVOKABLE void     endHeldButtons() {}

    // the entity of the current test, owned by the test
    static QObject* s_entity;
};

QObject* EntityControllerStub::s_entity = nullptr;

template <typename T>
QObject* singleton(QQmlEngine*, QJSEngine*) {
    return new T;
}

// the setting "Coverflow in media browser" of the current test
bool s_coverflow = false;

// the settings and device information the screens read
QObject* values(QQmlEngine*, QJSEngine*) {
    auto* map = new QQmlPropertyMap;
    map->insert(QStringLiteral("shrinkPausedArtwork"), false);
    map->insert(QStringLiteral("mediaCoverflowDefault"), s_coverflow);
    map->insert(QStringLiteral("showBatteryEveryWhere"), false);
    map->insert(QStringLiteral("showBatteryPercentage"), false);
    map->insert(QStringLiteral("modelNumber"), QStringLiteral("DEV"));
    map->insert(QStringLiteral("isConnected"), true);
    map->insert(QStringLiteral("currentNetwork"), QVariantMap{{QStringLiteral("signalStrength"), 3}});
    map->insert(QStringLiteral("level"), 100);
    map->insert(QStringLiteral("low"), false);
    map->insert(QStringLiteral("isCharging"), false);
    return map;
}

}  // namespace

class testMediaPlayerControls : public QObject {
    Q_OBJECT

 private slots:
    void initTestCase();
    void init();
    void cleanup();

    void buttonsFollowTheFeatures_data();
    void buttonsFollowTheFeatures();
    void progressFollowsTheFeatures_data();
    void progressFollowsTheFeatures();
    void widgetRowFollowsTheFeatures();

    void searchEndsWithTheFeature();
    void searchAndBrowseEndTogether();
    void playerWithoutBrowsing_data();
    void playerWithoutBrowsing();

 private:
    static void addViews();
    // the features as the core reports them in an entity_change event
    void setFeatures(const QStringList& names) { player->updateFeatures<MediaPlayerFeatures::Enum>(names); }
    // the media widget or a media player screen, in the window
    QQuickItem* createView(const QString& url);
    // all items of the view, also the delegates and loaded items, which are children in the item tree only
    static QList<QQuickItem*> items(QQuickItem* view);
    // the icons of the control buttons that are shown, sorted by name
    static QStringList buttons(QQuickItem* view);
    static QQuickItem* progressSlider(QQuickItem* view);

    // the media browser, opened in the window
    QObject* openBrowser();
    // all items of the media browser
    static QList<QQuickItem*> browserItems(QObject* browser);
    static QQuickItem*        searchInput(QObject* browser);
    // whether the media browser shows a text, for example the title of an item
    static bool showsText(QObject* browser, const QString& text);
    // a tap on the button at the right of the header: the magnifier, or the ✕ of a running search
    void             tapSearchButton(QObject* browser);
    void             pressBack() { emit input() -> keyPressedFor(input()->activeItem(), QStringLiteral("BACK")); }
    void             releaseBack() { emit input() -> keyReleasedFor(input()->activeItem(), QStringLiteral("BACK")); }
    InputController* input() { return qobject_cast<InputController*>(ui.inputController()); }

    QQmlEngine*   engine = nullptr;
    QQuickWindow* window = nullptr;
    UiStub        ui;
    ResourceStub  resource;
    KeyboardStub  keyboard;
    LoadingStub   loading;
    Colors        colors;
    Fonts         fonts;
    MediaPlayer*  player = nullptr;
};

void testMediaPlayerControls::initTestCase() {
    qmlRegisterSingletonType<HapticStub>("Haptic", 1, 0, "Haptic", &singleton<HapticStub>);
    qmlRegisterSingletonType<EntityControllerStub>("Entity.Controller", 1, 0, "EntityController",
                                                   &singleton<EntityControllerStub>);
    qmlRegisterUncreatableType<Base>("Entity.Controller", 1, 0, "EntityTypes", "Enum is not a type");
    qmlRegisterUncreatableType<MediaPlayerStates>("Entity.MediaPlayer", 1, 0, "MediaPlayerStates",
                                                  "Enum is not a type");
    qmlRegisterUncreatableType<MediaPlayerFeatures>("Entity.MediaPlayer", 1, 0, "MediaPlayerFeatures",
                                                    "Enum is not a type");
    qmlRegisterUncreatableType<MediaPlayerRepeatMode>("Entity.MediaPlayer", 1, 0, "MediaPlayerRepeatMode",
                                                      "Enum is not a type");
    // imported by TouchSlider.qml
    for (const char* module : {"Entity.Light", "Entity.Cover"}) {
        qmlRegisterUncreatableType<HapticStub>(module, 1, 0, "Unused", "Stub");
    }
    for (const char* name : {"Config", "HwInfo", "Wifi", "Battery"}) {
        qmlRegisterSingletonType<QQmlPropertyMap>(name, 1, 0, name, &values);
    }
    qmlRegisterSingletonType<QQmlPropertyMap>("Integration.Controller", 1, 0, "IntegrationController", &values);
    qmlRegisterSingletonType<QQmlPropertyMap>("Wifi.SignalStrength", 1, 0, "SignalStrength", &values);
}

void testMediaPlayerControls::init() {
    player = new MediaPlayer(QStringLiteral("player-1"), QVariantMap{{QStringLiteral("en"), QStringLiteral("Player")}},
                             QStringLiteral("en"), QString(), QString(), QString(), QStringList(), true,
                             QVariantMap{{QStringLiteral("state"), QStringLiteral("PLAYING")},
                                         {QStringLiteral("media_duration"), 200},
                                         {QStringLiteral("source_list"), QStringList{QStringLiteral("HDMI 1")}}},
                             QVariantMap(), QStringLiteral("integration-1"), this);
    QQmlEngine::setObjectOwnership(player, QQmlEngine::CppOwnership);
    EntityControllerStub::s_entity = player;

    engine = new QQmlEngine;
    engine->rootContext()->setContextProperty("ui", &ui);
    engine->rootContext()->setContextProperty("colors", &colors);
    engine->rootContext()->setContextProperty("fonts", &fonts);
    engine->rootContext()->setContextProperty("resource", &resource);
    engine->rootContext()->setContextProperty("keyboard", &keyboard);
    engine->rootContext()->setContextProperty("loading", &loading);

    window = new QQuickWindow;
    window->resize(480, 850);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
}

void testMediaPlayerControls::cleanup() {
    delete window;
    window = nullptr;
    delete engine;
    engine = nullptr;
    EntityControllerStub::s_entity = nullptr;
    delete player;
    player = nullptr;
    keyboard.hide();
    s_coverflow = false;
}

QQuickItem* testMediaPlayerControls::createView(const QString& url) {
    QQmlComponent component(engine, QUrl(url));
    if (component.isError()) {
        qWarning() << component.errors();
        return nullptr;
    }

    QObject* created = component.createWithInitialProperties(
        QVariantMap{{QStringLiteral("parent"), QVariant::fromValue(window->contentItem())},
                    {QStringLiteral("entityId"), player->getId()},
                    {QStringLiteral("entityObj"), QVariant::fromValue<QObject*>(player)},
                    {QStringLiteral("width"), 480},
                    {QStringLiteral("height"), 850}});
    auto* view = qobject_cast<QQuickItem*>(created);
    if (!view) {
        delete created;
    }
    return view;
}

QList<QQuickItem*> testMediaPlayerControls::items(QQuickItem* view) {
    QList<QQuickItem*> all{view};
    for (int i = 0; i < all.size(); ++i) {
        all.append(all.at(i)->childItems());
    }
    return all;
}

QStringList testMediaPlayerControls::buttons(QQuickItem* view) {
    static const QStringList kControls{QStringLiteral("uc:shuffle"), QStringLiteral("uc:repeat"),
                                       QStringLiteral("uc:album-collection"), QStringLiteral("uc:grid-2")};
    QStringList              shown;
    for (QQuickItem* item : items(view)) {
        const QString icon = item->property("icon").toString();
        if (item->isVisible() && kControls.contains(icon)) {
            shown.append(icon);
        }
    }
    shown.sort();
    return shown;
}

QQuickItem* testMediaPlayerControls::progressSlider(QQuickItem* view) {
    for (QQuickItem* item : items(view)) {
        if (item->inherits("QQuickSlider")) {
            return item;
        }
    }
    return nullptr;
}

void testMediaPlayerControls::addViews() {
    QTest::addColumn<QString>("url");

    QTest::newRow("widget") << QString::fromLatin1(kWidget);
    for (const char* deviceClass : {"Receiver", "Set_top_box", "Speaker", "Streaming_box", "Tv"}) {
        QTest::newRow(deviceClass)
            << QStringLiteral("qrc:/components/entities/media_player/deviceclass/%1.qml").arg(deviceClass);
    }
}

void testMediaPlayerControls::buttonsFollowTheFeatures_data() {
    addViews();
}

void testMediaPlayerControls::buttonsFollowTheFeatures() {
    QFETCH(QString, url);

    const QStringList album{QStringLiteral("Shuffle"), QStringLiteral("Repeat"), QStringLiteral("Browse_media"),
                            QStringLiteral("Select_source")};
    const QStringList albumButtons{QStringLiteral("uc:album-collection"), QStringLiteral("uc:grid-2"),
                                   QStringLiteral("uc:repeat"), QStringLiteral("uc:shuffle")};

    setFeatures(album);
    QScopedPointer<QQuickItem> view(createView(url));
    QVERIFY(view);
    QTRY_COMPARE(buttons(view.data()), albumButtons);

    // a radio station: no shuffle and repeat
    setFeatures({QStringLiteral("Browse_media"), QStringLiteral("Select_source")});
    QCOMPARE(buttons(view.data()), QStringList({QStringLiteral("uc:album-collection"), QStringLiteral("uc:grid-2")}));

    setFeatures({QStringLiteral("Search_media")});
    QCOMPARE(buttons(view.data()), QStringList({QStringLiteral("uc:album-collection")}));

    setFeatures({QStringLiteral("Repeat")});
    QCOMPARE(buttons(view.data()), QStringList({QStringLiteral("uc:repeat")}));

    // and back to an album
    setFeatures(album);
    QCOMPARE(buttons(view.data()), albumButtons);
}

void testMediaPlayerControls::progressFollowsTheFeatures_data() {
    addViews();
}

void testMediaPlayerControls::progressFollowsTheFeatures() {
    QFETCH(QString, url);

    const QStringList track{QStringLiteral("Media_duration"), QStringLiteral("Media_position"), QStringLiteral("Seek")};

    setFeatures(track);
    QScopedPointer<QQuickItem> view(createView(url));
    QVERIFY(view);
    QTRY_VERIFY(progressSlider(view.data()));
    QQuickItem* slider = progressSlider(view.data());
    QTRY_VERIFY(slider->isVisible());
    QVERIFY(slider->isEnabled());

    // the position is shown, but cannot be changed
    setFeatures({QStringLiteral("Media_duration"), QStringLiteral("Media_position")});
    QVERIFY(slider->isVisible());
    QVERIFY(!slider->isEnabled());

    // one of the two features is not enough
    setFeatures({QStringLiteral("Media_duration")});
    QVERIFY(!slider->isVisible());

    setFeatures(track);
    QVERIFY(slider->isVisible());
    QVERIFY(slider->isEnabled());
}

// the row takes its height from the artwork only while it has a button
void testMediaPlayerControls::widgetRowFollowsTheFeatures() {
    setFeatures({QStringLiteral("Shuffle"), QStringLiteral("Repeat")});
    QScopedPointer<QQuickItem> view(createView(QString::fromLatin1(kWidget)));
    QVERIFY(view);
    QCOMPARE(view->property("controlsContainerHeight").toInt(), 80);

    setFeatures({QStringLiteral("Play_pause")});
    QCOMPARE(view->property("controlsContainerHeight").toInt(), 0);

    setFeatures({QStringLiteral("Repeat")});
    QCOMPARE(view->property("controlsContainerHeight").toInt(), 80);
}

QObject* testMediaPlayerControls::openBrowser() {
    QQmlComponent component(engine, QUrl(QString::fromLatin1(kBrowser)));
    QObject*      browser = component.createWithInitialProperties(
        QVariantMap{{QStringLiteral("parent"), QVariant::fromValue(window->contentItem())},
                         {QStringLiteral("entityObj"), QVariant::fromValue<QObject*>(player)}});
    if (!browser) {
        qWarning() << component.errors();
        return nullptr;
    }
    QMetaObject::invokeMethod(browser, "open");
    return browser;
}

QList<QQuickItem*> testMediaPlayerControls::browserItems(QObject* browser) {
    return items(browser->property("contentItem").value<QQuickItem*>());
}

QQuickItem* testMediaPlayerControls::searchInput(QObject* browser) {
    for (QQuickItem* item : browserItems(browser)) {
        if (item->inherits("QQuickTextField")) {
            return item;
        }
    }
    return nullptr;
}

bool testMediaPlayerControls::showsText(QObject* browser, const QString& text) {
    for (QQuickItem* item : browserItems(browser)) {
        if (item->isVisible() && item->property("text").toString() == text) {
            return true;
        }
    }
    return false;
}

void testMediaPlayerControls::tapSearchButton(QObject* browser) {
    for (QQuickItem* item : browserItems(browser)) {
        const QString icon = item->property("icon").toString();
        if (item->isVisible() && item->mapToScene(QPointF(0, 0)).x() > 400 &&
            (icon == QLatin1String("uc:magnifying-glass") || icon == QLatin1String("uc:xmark"))) {
            QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
                              item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint());
            return;
        }
    }
    QFAIL("no search button");
}

// Regression: the ✕ disappeared with search_media, but the browser stayed in search mode and sent what was typed
void testMediaPlayerControls::searchEndsWithTheFeature() {
    setFeatures({QStringLiteral("Browse_media"), QStringLiteral("Search_media")});
    QSignalSpy browseSpy(player, &MediaPlayer::browseMediaRequested);
    QSignalSpy searchSpy(player, &MediaPlayer::searchMediaRequested);

    QScopedPointer<QObject> browser(openBrowser());
    QVERIFY(browser);
    QTRY_VERIFY(browser->property("opened").toBool());
    QCOMPARE(browseSpy.count(), 1);
    QVERIFY(!browser->property("searchMode").toBool());

    tapSearchButton(browser.data());
    QVERIFY(browser->property("searchMode").toBool());
    QVERIFY(keyboard.active());
    searchInput(browser.data())->setProperty("text", QStringLiteral("beat"));
    QTRY_COMPARE(searchSpy.count(), 1);

    // features that still contain search_media don't disturb the search
    setFeatures({QStringLiteral("Browse_media"), QStringLiteral("Search_media"), QStringLiteral("Shuffle")});
    QVERIFY(browser->property("searchMode").toBool());

    // the term is changed, and the feature is gone before it is sent
    searchInput(browser.data())->setProperty("text", QStringLiteral("beatles"));
    setFeatures({QStringLiteral("Browse_media")});
    QVERIFY(!browser->property("searchMode").toBool());
    QVERIFY(!keyboard.active());
    QCOMPARE(searchInput(browser.data())->property("text").toString(), QString());
    QCOMPARE(browseSpy.count(), 2);
    QVERIFY(browser->property("opened").toBool());

    // neither the debounce nor the Retry of an earlier error sends a search
    QTest::qWait(1000);
    QMetaObject::invokeMethod(browser.data(), "doSearch", Q_ARG(QVariant, QStringLiteral("beat")));
    QCOMPARE(searchSpy.count(), 1);
}

// nothing is left to show
void testMediaPlayerControls::searchAndBrowseEndTogether() {
    setFeatures({QStringLiteral("Browse_media"), QStringLiteral("Search_media")});
    QSignalSpy browseSpy(player, &MediaPlayer::browseMediaRequested);

    QScopedPointer<QObject> browser(openBrowser());
    QVERIFY(browser);
    QTRY_VERIFY(browser->property("opened").toBool());
    tapSearchButton(browser.data());
    QVERIFY(browser->property("searchMode").toBool());

    setFeatures({QStringLiteral("Play_pause")});
    QTRY_VERIFY(!browser->property("visible").toBool());
    QVERIFY(!keyboard.active());
    QCOMPARE(browseSpy.count(), 1);
}

void testMediaPlayerControls::playerWithoutBrowsing_data() {
    QTest::addColumn<bool>("coverflow");
    QTest::addColumn<bool>("back");

    QTest::newRow("list, left with the button") << false << false;
    QTest::newRow("list, left with BACK") << false << true;
    QTest::newRow("coverflow setting") << true << false;
}

// Regression: a player with search_media, but without browse_media, got a browse_media request it doesn't support
void testMediaPlayerControls::playerWithoutBrowsing() {
    QFETCH(bool, coverflow);
    QFETCH(bool, back);

    s_coverflow = coverflow;
    setFeatures({QStringLiteral("Search_media")});
    QSignalSpy browseSpy(player, &MediaPlayer::browseMediaRequested);
    QSignalSpy searchSpy(player, &MediaPlayer::searchMediaRequested);

    QScopedPointer<QObject> browser(openBrowser());
    QVERIFY(browser);
    QTRY_VERIFY(browser->property("opened").toBool());
    QCOMPARE(browser->property("coverFlowMode").toBool(), coverflow);
    QVERIFY(browser->property("searchMode").toBool());
    QVERIFY(keyboard.active());
    QVERIFY(!browser->property("isLoading").toBool());

    searchInput(browser.data())->setProperty("text", QStringLiteral("beat"));
    QTRY_COMPARE(searchSpy.count(), 1);
    uc::core::BrowseMediaItem album;
    album.mediaId = QStringLiteral("album-1");
    album.title = QStringLiteral("Abbey Road");
    player->onSearchMediaRequested(1);
    player->onSearchMediaResult(1, {album}, uc::core::Pagination());
    QTRY_VERIFY(showsText(browser.data(), album.title));

    if (back) {
        // the first press hides the keyboard only
        pressBack();
        releaseBack();
        QVERIFY(!keyboard.active());
        QVERIFY(browser->property("searchMode").toBool());
        pressBack();
        releaseBack();
    } else {
        tapSearchButton(browser.data());
    }
    QTRY_VERIFY(!browser->property("visible").toBool());
    QVERIFY(!keyboard.active());
    QCOMPARE(browseSpy.count(), 0);
}

int main(int argc, char* argv[]) {
    // a build host has no OpenGL context for the offscreen platform
    if (qEnvironmentVariableIsEmpty("QT_QUICK_BACKEND")) {
        qputenv("QT_QUICK_BACKEND", QByteArray("software"));
    }
    QGuiApplication         app(argc, argv);
    testMediaPlayerControls test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_media_player_controls.moc"

// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

// The screen stack of the real main.qml: its containers with the real main screen (MainContainer.qml), the real
// profile page and settings (Profile.qml, settings/Settings.qml), a real entity screen (the button screen, a
// BaseDetail) for a real entity::Button and the real charging screen, with the real InputController behind
// ui.inputController and stubs for the rest. The keys are sent to the window like the device delivers them.
//
// Regression: a black screen after HOME that no key and no touch left. An entity screen opened on top of another
// screen (main.qml's third container, open(true)) hid the main screen when it opened and hid it again when it closed,
// expecting the screen below to show it once it closes itself. Below a screen that never hid it, the profile page
// with the settings, nothing ever showed it again: after the screen on top was closed, BACK and HOME closed the
// profile page and the main screen owned the input while it was hidden - transparent, shrunk and disabled for
// touches. The charging screen returned to it as well. The same happened when the screen
// below closed first (an activity turned off from its POWER button while an entity of its menu was open).
//
// Regression: an activity started through the Core-API, with "Open activities started with the API" on, replaced the
// open screens while an entity screen was open on top of an activity's screen, and opened out of view: the screen on
// top had moved the second container aside, and only its closing moved it back. A black screen until BACK, and the
// next screens of the container out of view as well.

#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExpression>
#include <QQuickItem>
#include <QQuickWindow>
#include <QStandardItemModel>
#include <QStringListModel>
#include <QTime>
#include <QTimer>
#include <QtTest>
#include <functional>

#include "commandRecorder.h"
#include "hardware/hardwareModel.h"
#include "ui/colors.h"
#include "ui/entity/activity.h"
#include "ui/entity/button.h"
#include "ui/entity/entity.h"
#include "ui/entity/mediaPlayer.h"
#include "ui/entity/remote.h"
#include "ui/fonts.h"
#include "ui/inputController.h"

using uc::ui::Colors;
using uc::ui::Fonts;
using uc::ui::InputController;
using uc::ui::entity::Activity;
using uc::ui::entity::Button;
using uc::ui::entity::MediaPlayer;
using uc::ui::entity::Remote;

namespace {

// a model the screens count, for the badges of the profile page
class CountStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(int count READ count CONSTANT)

 public:
    using QObject::QObject;
    int count() const { return 0; }
};

// ui.profile: an unrestricted profile
class ProfileStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString name READ name CONSTANT)
    Q_PROPERTY(QString icon READ icon CONSTANT)
    Q_PROPERTY(bool restricted READ restricted CONSTANT)

 public:
    using QObject::QObject;
    QString id() const { return QStringLiteral("profile-1"); }
    QString name() const { return QStringLiteral("Home"); }
    QString icon() const { return QStringLiteral("uc:user"); }
    bool    restricted() const { return false; }
};

// a model with the named roles of the pages (pages.h) and of the entries of a page's activity bar (pageItemList.h)
class RoleModel : public QStandardItemModel {
    Q_OBJECT

 public:
    using QStandardItemModel::QStandardItemModel;

    void add(const QVariantMap &values) {
        QHash<int, QByteArray> roles;
        auto                  *item = new QStandardItem;
        int                    role = Qt::UserRole;
        for (auto i = values.cbegin(); i != values.cend(); ++i) {
            roles.insert(++role, i.key().toUtf8());
            item->setData(i.value(), role);
        }
        setItemRoleNames(roles);
        appendRow(item);
    }
};

// The `ui` context property as far as the main screen, the profile page and the screens use it (uiController.h).
class UiStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject *inputController READ inputController CONSTANT)
    Q_PROPERTY(QObject *profile READ profile CONSTANT)
    Q_PROPERTY(QObject *profiles READ profiles CONSTANT)
    Q_PROPERTY(QObject *pages READ pages CONSTANT)
    Q_PROPERTY(bool editMode MEMBER m_editMode NOTIFY editModeChanged)
    Q_PROPERTY(bool showHelp MEMBER m_showHelp NOTIFY showHelpChanged)
    Q_PROPERTY(bool keyNavigationEnabled READ yes CONSTANT)
    Q_PROPERTY(bool keyNavigationActive READ yes CONSTANT)
    Q_PROPERTY(bool coreConnected READ yes CONSTANT)
    Q_PROPERTY(bool isConnecting READ no CONSTANT)
    Q_PROPERTY(bool isOnboarding READ no CONSTANT)
    Q_PROPERTY(int width READ width CONSTANT)
    Q_PROPERTY(int height READ height CONSTANT)
    Q_PROPERTY(int cornerRadiusSmall READ cornerRadiusSmall CONSTANT)
    Q_PROPERTY(int cornerRadiusLarge READ cornerRadiusLarge CONSTANT)
    Q_PROPERTY(QTime time READ time CONSTANT)
    Q_PROPERTY(double globalBrightness READ zero CONSTANT)
    Q_PROPERTY(double ratio READ one CONSTANT)
    // hides the button simulator window of main.qml
    Q_PROPERTY(bool showRegulatoryInfo READ yes CONSTANT)
    Q_PROPERTY(QObject *notification READ notification CONSTANT)

 public:
    explicit UiStub(QObject *parent = nullptr)
        : QObject(parent), m_input(uc::hw::HardwareModel::DEV), m_profiles(this), m_pages(this), m_profile(this) {}

    QObject *inputController() { return &m_input; }
    QObject *profile() { return &m_profile; }
    QObject *profiles() { return &m_profiles; }
    QObject *pages() { return &m_pages; }
    bool     yes() const { return true; }
    bool     no() const { return false; }
    int      width() const { return 480; }
    int      height() const { return 850; }
    int      cornerRadiusSmall() const { return 10; }
    int      cornerRadiusLarge() const { return 20; }
    QTime    time() const { return QTime(12, 0); }
    double   zero() const { return 0; }
    double   one() const { return 1; }
    QObject *notification() { return nullptr; }

    Q_INVOKABLE QString createQrCode(const QString &) { return QString(); }
    Q_INVOKABLE void    createNotification(const QString &, bool = false) {}
    Q_INVOKABLE void    createActionableNotification(const QString &, const QString &) {}
    Q_INVOKABLE void    getProfilesFromCore() {}
    Q_INVOKABLE void    setTimeOut(int msec, QJSValue callback) {
        QTimer::singleShot(msec, this, [callback]() mutable { callback.call(); });
    }

    InputController *input() { return &m_input; }
    RoleModel       *pageModel() { return &m_pages; }
    Q_INVOKABLE void updatePageItems(const QString &) {}

 signals:
    void editModeChanged();
    void showHelpChanged();
    // main.qml loads the main screen, the start-up screen closes
    void configLoaded();

 private:
    InputController  m_input;
    QStringListModel m_profiles;
    RoleModel        m_pages;
    ProfileStub      m_profile;
    bool             m_editMode = false;
    bool             m_showHelp = false;
};

// `resource` (resources.h): no icon files
class ResourceStub : public QObject {
    Q_OBJECT
 public:
    Q_INVOKABLE QString getIcon(const QString &id, const QString &suffix = QString()) {
        Q_UNUSED(id)
        Q_UNUSED(suffix)
        return QString();
    }
    Q_INVOKABLE QSize       getIconSize(const QString &, int, int) { return QSize(-1, -1); }
    Q_INVOKABLE QStringList getIconList() { return {}; }
    Q_INVOKABLE QStringList getCustomIconList() { return {}; }
    Q_INVOKABLE QString     getIconPlaceholder() { return QString(); }
};

// the singletons the screens import, as far as they use them
class HapticStub : public QObject {
    Q_OBJECT
 public:
    enum Effects { Click = 0, Buzz = 1, Error = 2, Bump = 3 };
    Q_ENUM(Effects)

    Q_INVOKABLE void play(int) {}
};

class ConfigStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool clock24h READ yes CONSTANT)
    Q_PROPERTY(bool webConfiguratorEnabled READ no CONSTANT)
    Q_PROPERTY(QString webConfiguratorAddress READ empty CONSTANT)
    Q_PROPERTY(QString webConfiguratorPin READ pin CONSTANT)
    Q_PROPERTY(bool entityButtonFuncInverted READ no CONSTANT)
    Q_PROPERTY(bool showBatteryPercentage READ no CONSTANT)
    Q_PROPERTY(bool showBatteryEveryWhere READ no CONSTANT)
    Q_PROPERTY(QString currentProfileId READ empty CONSTANT)
    Q_PROPERTY(bool openActivityOnApiStart READ yes CONSTANT)
    Q_PROPERTY(QString language READ language CONSTANT)
    Q_PROPERTY(QString voiceAssistantId READ empty CONSTANT)

 public:
    bool    yes() const { return true; }
    bool    no() const { return false; }
    QString empty() const { return QString(); }
    QString pin() const { return QStringLiteral("0000"); }
    QString language() const { return QStringLiteral("en_US"); }

    Q_INVOKABLE void    getConfig() {}
    Q_INVOKABLE void    generateNewWebConfigPin() {}
    Q_INVOKABLE QString webConfiguratorUrl(const QString &, bool) { return QString(); }
};

// Wifi.currentNetwork
class NetworkStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(int signalStrength READ signalStrength CONSTANT)

 public:
    using QObject::QObject;
    int signalStrength() const { return 0; }
};

class WifiStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString ipAddress READ empty CONSTANT)
    Q_PROPERTY(bool isConnected READ yes CONSTANT)
    Q_PROPERTY(QObject *currentNetwork READ currentNetwork CONSTANT)

 public:
    QString          empty() const { return QString(); }
    bool             yes() const { return true; }
    QObject         *currentNetwork() { return &m_network; }
    Q_INVOKABLE void getWifiStatus() {}

 private:
    NetworkStub m_network;
};

// Battery: the power supply brings up the charging screen (main.qml)
class BatteryStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(int level READ level CONSTANT)
    Q_PROPERTY(bool isCharging READ yes CONSTANT)
    Q_PROPERTY(bool low READ no CONSTANT)
    Q_PROPERTY(bool powerSupply MEMBER m_powerSupply NOTIFY powerSupplyChanged)

 public:
    int  level() const { return 80; }
    bool yes() const { return true; }
    bool no() const { return false; }

    void setPowerSupply(bool value) {
        m_powerSupply = value;
        emit powerSupplyChanged(value);
    }

    // the instance of the current engine
    static BatteryStub *s_current;
    static QObject     *qmlInstance(QQmlEngine *, QJSEngine *) {
        s_current = new BatteryStub;
        return s_current;
    }

 signals:
    void powerSupplyChanged(bool value);

 private:
    bool m_powerSupply = false;
};

BatteryStub *BatteryStub::s_current = nullptr;

// Power: main.qml shows its window while the display is on
class PowerStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool windowShown READ yes CONSTANT)

 public:
    bool yes() const { return true; }

 signals:
    void powerModeChanged(int fromPowerMode, int toPowerMode);
};

class SoundEffectsStub : public QObject {
    Q_OBJECT
 public:
    enum Effects { BatteryCharge = 0, Confirm = 1, Error = 2 };
    Q_ENUM(Effects)

    Q_INVOKABLE void play(int) {}
};

class SoftwareUpdateStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool updateAvailable READ no CONSTANT)

 public:
    bool no() const { return false; }
};

// Entity.Controller: BaseDetail fetches the entity when its screen opens, main.qml opens an activity the core reports
// as started through the API. Every entity of the test has the button screen.
class EntityControllerStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool resumePending READ no CONSTANT)
    Q_PROPERTY(bool resumeWindow READ no CONSTANT)
    Q_PROPERTY(int resumeTimeout READ zero CONSTANT)
    Q_PROPERTY(bool commandInProgress READ no CONSTANT)

 public:
    bool                 no() const { return false; }
    int                  zero() const { return 0; }
    Q_INVOKABLE void     refreshEntity(const QString &) {}
    Q_INVOKABLE void     loadFeatures(const QString &) {}
    Q_INVOKABLE void     endHeldButtons() {
        for (QObject *e : qAsConst(s_entities)) {
            if (auto holdable = qobject_cast<uc::ui::entity::HoldableEntity *>(e)) {
                holdable->endHeldButtons();
            }
        }
    }
    Q_INVOKABLE void setEntityState(const QString &, int) {}
    Q_INVOKABLE void onEntityCommand(const QString &entityId, const QString &command, const QVariantMap &) {
        s_commands.append(entityId + QLatin1Char(' ') + command);
    }
    Q_INVOKABLE QObject *get(const QString &id) { return s_entities.value(id); }
    Q_INVOKABLE QUrl     screenUrl(QObject *) {
        return QUrl(QStringLiteral("qrc:/components/entities/button/deviceclass/Button.qml"));
    }
    Q_INVOKABLE int checkSequenceReadiness(const QString &, const QString &) { return -1; }

    // the entities of the current test, owned by the test
    static QHash<QString, QObject *> s_entities;
    // the commands a screen sent itself, not through the entity
    static QStringList s_commands;

    // the instance of the current engine
    static EntityControllerStub *s_current;
    static QObject              *qmlInstance(QQmlEngine *, QJSEngine *) {
        s_current = new EntityControllerStub;
        return s_current;
    }

 signals:
    void activityStartedExternally(QString entityId);
};

QHash<QString, QObject *> EntityControllerStub::s_entities;
QStringList               EntityControllerStub::s_commands;
EntityControllerStub     *EntityControllerStub::s_current = nullptr;

// WebView.Controller: main.qml opens the web view that the core's `open` command asks for
class WebViewControllerStub : public QObject {
    Q_OBJECT

 signals:
    void openRequested(QString entityId);
};

class IntegrationControllerStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject *integrationsModel READ model CONSTANT)

 public:
    QObject *model() { return &m_model; }

 private:
    CountStub m_model;
};

class DockControllerStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject *configuredDocks READ model CONSTANT)

 public:
    QObject *model() { return &m_model; }

 private:
    CountStub m_model;
};

// an empty singleton for a module that is imported, but not used by the screens of the test
class EmptyStub : public QObject {
    Q_OBJECT
};

// the enum types of a module that is imported, but whose values the screens of the test do not need
class EnumStub : public QObject {
    Q_OBJECT
};

template <typename T>
QObject *singleton(QQmlEngine *, QJSEngine *) {
    return new T;
}

// the warnings of the QML engine, with the one of the main screen that showed itself (MainContainer.qml)
QStringList warnings;

const QString kShownWarning = QStringLiteral("Main screen hidden with nothing open on top of it: showing it");

QtMessageHandler previousHandler = nullptr;

QVariantMap available() {
    return QVariantMap{{QStringLiteral("state"), QStringLiteral("AVAILABLE")}};
}

void messageHandler(QtMsgType type, const QMessageLogContext &context, const QString &message) {
    if (type == QtWarningMsg) {
        warnings.append(message);
    }
    previousHandler(type, context, message);
}

}  // namespace

class testScreenStack : public QObject {
    Q_OBJECT

 private slots:
    void initTestCase();
    void cleanupTestCase();
    void init();
    void cleanup();

    void homeAfterAScreenOnTopOfTheSettingsShowsTheMainScreen_data();
    void homeAfterAScreenOnTopOfTheSettingsShowsTheMainScreen();
    void aScreenOnTheMainScreenShowsItWhenItCloses_data();
    void aScreenOnTheMainScreenShowsItWhenItCloses();
    void aScreenOnTopOfAnEntityScreenKeepsTheMainScreenHidden();
    void aScreenOnTopOfAnEntityScreenThatClosedFirstLeavesTheMainScreenShown();
    void anActivityStartedThroughTheApiOverAScreenOnTopOpensInView();
    void homeShowsAHiddenMainScreen();
    void theChargingScreenReturnsToAShownMainScreen();

    void aHeldKeyOnAControlScreenActsOnce();
    void mediaPlayerScreen_heldKeys_data();
    void mediaPlayerScreen_heldKeys();
    void remoteScreen_heldKeys();
    void activityScreen_heldKeys();
    void activityScreen_videoStreamWidgetBelowAnEntity();
    void activityBar_mediaPlayer();
    void activityBar_activityMapping();
    void activityBar_losingTheInputEndsTheHold();

 private:
    Button     *createEntity(const QString &id);
    QQuickItem *mainScreen() const;
    // main.qml's containerSecond and containerThird (Popups) and their loaders
    QObject    *container(const char *name) const { return window->findChild<QObject *>(name); }
    QObject    *loader(const char *name, const char *alias) const;
    QObject    *secondLoader() const { return loader("containerSecond", "loader"); }
    QObject    *thirdLoader() const { return loader("containerThird", "loaderThird"); }
    QQuickItem *secondScreen() const {
        return qobject_cast<QQuickItem *>(secondLoader()->property("item").value<QObject *>());
    }
    QQuickItem *thirdScreen() const {
        return qobject_cast<QQuickItem *>(thirdLoader()->property("item").value<QObject *>());
    }
    bool        secondActive() const { return secondLoader()->property("active").toBool(); }
    bool        thirdActive() const { return thirdLoader()->property("active").toBool(); }
    QObject    *chargingScreen() const;
    QObject    *owner() const { return ui->input()->activeItem(); }
    bool        ownerIs(const char *qmlType) const;
    void        pressButton(Qt::Key key);
    void         sendKey(QEvent::Type type, Qt::Key key, bool autoRepeat = false);
    void         holdButton(Qt::Key key, int repeats);
    MediaPlayer *createPlayer(const QStringList &features);
    void         showActivityBar(const QString &entityId);
    void        tap(QQuickItem *item);
    bool        call(const QString &expression, const QVariantMap &arguments);
    bool load(const QString &source, uc::ui::entity::Base *screenEntity, const char *function = "loadSecondContainer");
    QQuickItem *openEntityScreen(
        uc::ui::entity::Base *screenEntity,
        const QString        &source = QStringLiteral("qrc:/components/entities/button/deviceclass/Button.qml"));
    void        openProfileSettings();
    QQuickItem *openScreenOnTop();
    void        closeScreen(QQuickItem *screen, bool withCloseButton);
    void        verifyMainScreenShownAndInFront();
    bool        shownWarning() const { return warnings.contains(kShownWarning); }

    QQmlApplicationEngine *engine = nullptr;
    QQuickWindow          *window = nullptr;
    QObject               *stackRoot = nullptr;
    UiStub                *ui = nullptr;
    ResourceStub           resource;
    Colors                 colors;
    Fonts                  fonts;
    Button                *entity = nullptr;
    Button                *entityBelow = nullptr;
    Button                *activity = nullptr;
};

void testScreenStack::initTestCase() {
    // chained to the handler of QtTest, which handles ignoreMessage()
    previousHandler = qInstallMessageHandler(messageHandler);
}

void testScreenStack::cleanupTestCase() {
    qInstallMessageHandler(previousHandler);
}

Button *testScreenStack::createEntity(const QString &id) {
    auto *created = new Button(id, QVariantMap{{QStringLiteral("en"), id}}, QStringLiteral("en"), QString(), QString(),
                               QString(), QStringList(), true, available(), QStringLiteral("test"), this);
    QQmlEngine::setObjectOwnership(created, QQmlEngine::CppOwnership);
    EntityControllerStub::s_entities.insert(id, created);
    return created;
}

void testScreenStack::init() {
    warnings.clear();
    ui = new UiStub(this);
    entity = createEntity(QStringLiteral("button.top"));
    entityBelow = createEntity(QStringLiteral("button.below"));
    activity = createEntity(QStringLiteral("button.activity"));

    engine = new QQmlApplicationEngine;
    engine->rootContext()->setContextProperty("ui", ui);
    engine->rootContext()->setContextProperty("colors", &colors);
    engine->rootContext()->setContextProperty("fonts", &fonts);
    engine->rootContext()->setContextProperty("resource", &resource);
    engine->load(QUrl("qrc:/main.qml"));
    QVERIFY(!engine->rootObjects().isEmpty());
    window = qobject_cast<QQuickWindow *>(engine->rootObjects().first());
    QVERIFY(window);
    // the size of the display, which main.qml sets as the window's minimum and maximum: the offscreen platform does
    // not apply them
    window->resize(480, 850);
    stackRoot = window->findChild<QObject *>("root");
    QVERIFY(stackRoot);
    // the on-screen keyboard out of view below the display, where the UI controller puts it (uiController.cpp)
    QObject *keyboard = window->findChild<QObject *>("keyboard");
    QVERIFY(keyboard);
    keyboard->setProperty("hiddenY", 850);
    keyboard->setProperty("visibleY", 850 - keyboard->property("height").toInt() + 2);
    QVERIFY(container("containerSecond") && container("containerThird"));
    QVERIFY(QTest::qWaitForWindowExposed(window));

    // the configuration arrived: main.qml loads the main screen
    emit ui->configLoaded();
    QTRY_VERIFY(mainScreen());
    QTRY_COMPARE(owner(), static_cast<QObject *>(mainScreen()));
    QCOMPARE(mainScreen()->state(), QStringLiteral("visible"));
}

void testScreenStack::cleanup() {
    delete engine;
    engine = nullptr;
    window = nullptr;
    stackRoot = nullptr;
    EntityControllerStub::s_entities.clear();
    EntityControllerStub::s_commands.clear();
    delete entity;
    entity = nullptr;
    delete entityBelow;
    entityBelow = nullptr;
    delete activity;
    activity = nullptr;
    delete ui;
    ui = nullptr;
}

QQuickItem *testScreenStack::mainScreen() const {
    return qobject_cast<QQuickItem *>(stackRoot->property("containerMainItem").value<QObject *>());
}

QObject *testScreenStack::loader(const char *name, const char *alias) const {
    return container(name)->property(alias).value<QObject *>();
}

QObject *testScreenStack::chargingScreen() const {
    for (QObject *object : window->findChildren<QObject *>()) {
        if (QString::fromLatin1(object->metaObject()->className())
                .startsWith(QLatin1String("ChargingScreen_QMLTYPE"))) {
            return object;
        }
    }
    return nullptr;
}

bool testScreenStack::ownerIs(const char *qmlType) const {
    return owner() && QString::fromLatin1(owner()->metaObject()->className()).startsWith(QLatin1String(qmlType));
}

// A button of the remote as the device delivers it to the window: no text, a press and a release. The input
// controller (event filter, path 1) and the focused item (path 2) see it.
void testScreenStack::pressButton(Qt::Key key) {
    QKeyEvent press(QEvent::KeyPress, key, Qt::NoModifier);
    QCoreApplication::sendEvent(window, &press);
    QKeyEvent release(QEvent::KeyRelease, key, Qt::NoModifier);
    QCoreApplication::sendEvent(window, &release);
}

void testScreenStack::sendKey(QEvent::Type type, Qt::Key key, bool autoRepeat) {
    QKeyEvent event(type, key, Qt::NoModifier, QString(), autoRepeat);
    QCoreApplication::sendEvent(window, &event);
}

// a held button as the device delivers it: one press, the auto-repeats and one release
void testScreenStack::holdButton(Qt::Key key, int repeats) {
    sendKey(QEvent::KeyPress, key);
    for (int i = 0; i < repeats; ++i) {
        sendKey(QEvent::KeyPress, key, true);
    }
    sendKey(QEvent::KeyRelease, key);
}

MediaPlayer *testScreenStack::createPlayer(const QStringList &features) {
    const QString id = QStringLiteral("media_player.tv");
    auto         *created =
        new MediaPlayer(id, QVariantMap{{QStringLiteral("en"), id}}, QStringLiteral("en"), QString(), QString(),
                        QString(), features, true, QVariantMap{{QStringLiteral("state"), QStringLiteral("PLAYING")}},
                        QVariantMap(), QStringLiteral("test"), ui);
    QQmlEngine::setObjectOwnership(created, QQmlEngine::CppOwnership);
    EntityControllerStub::s_entities.insert(id, created);
    return created;
}

// one page on the main screen whose activity bar has an entry for the entity
void testScreenStack::showActivityBar(const QString &entityId) {
    auto *entries = new RoleModel(ui);
    entries->add({{QStringLiteral("pageItemId"), entityId}});
    ui->pageModel()->add({{QStringLiteral("pageId"), QStringLiteral("page-1")},
                          {QStringLiteral("pageName"), QStringLiteral("Home")},
                          {QStringLiteral("pageImage"), QString()},
                          {QStringLiteral("pageImageDim"), 0.7},
                          {QStringLiteral("pageItems"), QVariant::fromValue<QObject *>(new RoleModel(ui))},
                          {QStringLiteral("pageActivities"), QVariant::fromValue<QObject *>(entries)}});

    // the page takes the buttons once its header has the entry
    const auto headerConfig = [this]() {
        QVariant config;
        auto    *page = mainScreen()->property("currentPage").value<QObject *>();
        if (page) {
            QMetaObject::invokeMethod(page, "headerButtonConfig", Q_RETURN_ARG(QVariant, config));
        }
        return config.value<QJSValue>();
    };
    QTRY_VERIFY(headerConfig().hasProperty(QStringLiteral("VOLUME_UP")));
}

void testScreenStack::tap(QQuickItem *item) {
    const QPoint center = item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, center);
}

// Evaluates a JavaScript expression in main.qml, with the arguments as names: its functions take default
// arguments, which leaves them out of the meta-object.
bool testScreenStack::call(const QString &expression, const QVariantMap &arguments) {
    QQmlContext context(qmlContext(window));
    for (auto i = arguments.cbegin(); i != arguments.cend(); ++i) {
        context.setContextProperty(i.key(), i.value());
    }
    QQmlExpression evaluation(&context, window, expression);
    evaluation.evaluate();
    if (evaluation.hasError()) {
        qWarning() << evaluation.error().toString();
        return false;
    }
    return true;
}

// main.qml loadSecondContainer() or loadThirdContainer(), with the parameters of an entity screen
bool testScreenStack::load(const QString &source, uc::ui::entity::Base *screenEntity, const char *function) {
    QVariantMap parameters;
    if (screenEntity) {
        parameters.insert(QStringLiteral("entityId"), screenEntity->getId());
        parameters.insert(QStringLiteral("entityObj"), QVariant::fromValue<QObject *>(screenEntity));
    }
    return call(QString::fromLatin1(function) + QStringLiteral("(testSource, testParameters)"),
                {{QStringLiteral("testSource"), QUrl(source)}, {QStringLiteral("testParameters"), parameters}});
}

// An entity screen as a page tile opens it (Page.qml, entities/Base.qml): in the second container. It slides up.
QQuickItem *testScreenStack::openEntityScreen(uc::ui::entity::Base *screenEntity, const QString &source) {
    if (!load(source, screenEntity)) {
        return nullptr;
    }
    if (!QTest::qWaitFor([&]() { return secondScreen() && owner() == secondScreen(); })) {
        return nullptr;
    }
    QQuickItem *screen = secondScreen();
    if (!QTest::qWaitFor([&]() { return screen->y() == 0.0; })) {
        return nullptr;
    }
    return screen;
}

// Profiles, then Settings with the keypad: the profile page as the status bar's profile icon opens it, DOWN shows the
// selection on its first entry, DOWN moves it to Settings, OK opens Settings.
void testScreenStack::openProfileSettings() {
    QVERIFY(load(QStringLiteral("qrc:/components/Profile.qml"), nullptr));
    QTRY_VERIFY(ownerIs("Profile_QMLTYPE"));
    QQuickItem *profile = secondScreen();
    QVERIFY(profile);
    // the menu fades in
    QTRY_COMPARE(profile->property("settingsSwipeView").value<QQuickItem *>()->opacity(), 1.0);

    pressButton(Qt::Key_Down);
    pressButton(Qt::Key_Down);
    pressButton(Qt::Key_Return);
    QTRY_VERIFY(ownerIs("Settings_QMLTYPE"));
    QCOMPARE(mainScreen()->state(), QStringLiteral("visible"));
}

// An entity screen on top of the screen that is open, as an activity's menu opens it (main.qml loadThirdContainer()).
QQuickItem *testScreenStack::openScreenOnTop() {
    QObject *ownerBefore = owner();
    if (!load(QStringLiteral("qrc:/components/entities/button/deviceclass/Button.qml"), entity, "loadThirdContainer")) {
        return nullptr;
    }
    if (!QTest::qWaitFor([&]() { return thirdScreen() && owner() == thirdScreen(); })) {
        return nullptr;
    }
    QQuickItem *screen = thirdScreen();
    // the third container slides in
    if (!QTest::qWaitFor([&]() { return screen->mapToScene(QPointF(0, 0)) == QPointF(0, 0); })) {
        return nullptr;
    }
    // the screen covers the main screen, which hides
    if (mainScreen()->state() != QStringLiteral("hidden") || ownerBefore == owner()) {
        return nullptr;
    }
    return screen;
}

// the screen's own close button (BaseDetail's iconClose) or BACK
void testScreenStack::closeScreen(QQuickItem *screen, bool withCloseButton) {
    if (withCloseButton) {
        QQuickItem *icon = screen->property("iconClose").value<QQuickItem *>();
        QVERIFY(icon);
        QVERIFY(!icon->childItems().isEmpty());
        tap(icon->childItems().first());
    } else {
        pressButton(Qt::Key_Exit);
    }
}

void testScreenStack::verifyMainScreenShownAndInFront() {
    QTRY_COMPARE(owner(), static_cast<QObject *>(mainScreen()));
    QVERIFY(!secondActive());
    QVERIFY(!thirdActive());
    QTRY_COMPARE(mainScreen()->state(), QStringLiteral("visible"));
    QTRY_COMPARE(mainScreen()->opacity(), 1.0);
    QTRY_COMPARE(mainScreen()->scale(), 1.0);
    QVERIFY(mainScreen()->isEnabled());
    QVERIFY(mainScreen()->isVisible());
}

// The steps of the report: Profiles, Settings, an entity screen on top of them, the screen closed with its close
// button or BACK, BACK to the profile page, HOME. The main screen is shown again when the screen on top closes, not
// only once nothing is left on top of it.
void testScreenStack::homeAfterAScreenOnTopOfTheSettingsShowsTheMainScreen_data() {
    QTest::addColumn<bool>("withCloseButton");

    QTest::newRow("closed with its close button") << true;
    QTest::newRow("closed with BACK") << false;
}

void testScreenStack::homeAfterAScreenOnTopOfTheSettingsShowsTheMainScreen() {
    QFETCH(bool, withCloseButton);

    openProfileSettings();
    QQuickItem *screen = openScreenOnTop();
    QVERIFY(screen);

    closeScreen(screen, withCloseButton);
    QTRY_VERIFY(ownerIs("Settings_QMLTYPE"));
    QTRY_VERIFY(!thirdActive());
    // the screen on top found the main screen shown, and shows it again
    QTRY_COMPARE(mainScreen()->state(), QStringLiteral("visible"));

    pressButton(Qt::Key_Exit);
    QTRY_VERIFY(ownerIs("Profile_QMLTYPE"));

    pressButton(Qt::Key_Home);
    verifyMainScreenShownAndInFront();
    QVERIFY2(!shownWarning(), "the main screen was left hidden");
}

// Without the profile page: the entity screen opened on the main screen (a page tile, a command of the core), closed
// with its close button, BACK or HOME.
void testScreenStack::aScreenOnTheMainScreenShowsItWhenItCloses_data() {
    QTest::addColumn<int>("how");

    QTest::newRow("closed with its close button") << 0;
    QTest::newRow("closed with BACK") << 1;
    QTest::newRow("closed with HOME") << 2;
}

void testScreenStack::aScreenOnTheMainScreenShowsItWhenItCloses() {
    QFETCH(int, how);

    QQuickItem *screen = openEntityScreen(entity);
    QVERIFY(screen);
    QCOMPARE(mainScreen()->state(), QStringLiteral("hidden"));

    if (how == 2) {
        pressButton(Qt::Key_Home);
    } else {
        closeScreen(screen, how == 0);
    }
    verifyMainScreenShownAndInFront();
    QVERIFY2(!shownWarning(), "the main screen was left hidden");
}

// An entity screen on top of another entity screen (an entity of an activity's menu): the main screen stays hidden
// until the screen below closes as well.
void testScreenStack::aScreenOnTopOfAnEntityScreenKeepsTheMainScreenHidden() {
    QQuickItem *below = openEntityScreen(entityBelow);
    QVERIFY(below);

    QQuickItem *screen = openScreenOnTop();
    QVERIFY(screen);

    pressButton(Qt::Key_Exit);
    QTRY_COMPARE(owner(), static_cast<QObject *>(below));
    QTRY_VERIFY(!thirdActive());
    // the screen below is shown again, the main screen stays behind it, hidden
    QTest::qWait(800);
    QCOMPARE(mainScreen()->state(), QStringLiteral("hidden"));
    QCOMPARE(mainScreen()->opacity(), 0.0);

    pressButton(Qt::Key_Exit);
    verifyMainScreenShownAndInFront();
    QVERIFY2(!shownWarning(), "the main screen was left hidden");
}

// The screen below closes while the entity screen on top is still open (an activity turned off from its POWER
// button, the core's readiness check took its time): it shows the main screen, and the screen on top leaves it shown.
void testScreenStack::aScreenOnTopOfAnEntityScreenThatClosedFirstLeavesTheMainScreenShown() {
    QQuickItem *below = openEntityScreen(entityBelow);
    QVERIFY(below);

    QQuickItem *screen = openScreenOnTop();
    QVERIFY(screen);

    QVERIFY(QMetaObject::invokeMethod(below, "close"));
    QTRY_VERIFY(!secondActive());
    QCOMPARE(owner(), static_cast<QObject *>(screen));
    QCOMPARE(mainScreen()->state(), QStringLiteral("visible"));

    pressButton(Qt::Key_Exit);
    QTRY_VERIFY(!thirdActive());
    verifyMainScreenShownAndInFront();
    // past the screen's close animation
    QTest::qWait(800);
    QCOMPARE(mainScreen()->state(), QStringLiteral("visible"));
    QVERIFY2(!shownWarning(), "the main screen was left hidden");
}

// An activity started through the Core-API, with "open activity on API start", while an entity screen is open on top
// of an activity's screen: both are dropped and the started activity's screen opens in view, where the screen on top
// had moved the second container away from.
void testScreenStack::anActivityStartedThroughTheApiOverAScreenOnTopOpensInView() {
    QQuickItem *below = openEntityScreen(entityBelow);
    QVERIFY(below);
    QVERIFY(openScreenOnTop());
    QObject *second = container("containerSecond");
    QTRY_COMPARE(second->property("x").toReal(), -480.0);

    emit EntityControllerStub::s_current->activityStartedExternally(activity->getId());
    QTRY_VERIFY(secondScreen() && secondScreen() != below && owner() == secondScreen());
    QQuickItem *screen = secondScreen();
    QCOMPARE(screen->property("entityId").toString(), activity->getId());
    QVERIFY(!thirdActive());
    QTRY_COMPARE(screen->y(), 0.0);
    // in view, at full size
    QCOMPARE(second->property("x").toReal(), 0.0);
    QCOMPARE(second->property("scale").toReal(), 1.0);
    QCOMPARE(screen->mapToScene(QPointF(0, 0)), QPointF(0, 0));
    QCOMPARE(mainScreen()->state(), QStringLiteral("hidden"));

    pressButton(Qt::Key_Exit);
    verifyMainScreenShownAndInFront();
    QVERIFY2(!shownWarning(), "the main screen was left hidden");
}

// Whatever left the main screen hidden with nothing on top of it: HOME shows it.
void testScreenStack::homeShowsAHiddenMainScreen() {
    mainScreen()->setState(QStringLiteral("hidden"));
    QTRY_COMPARE(mainScreen()->opacity(), 0.0);
    QCOMPARE(owner(), static_cast<QObject *>(mainScreen()));

    QTest::ignoreMessage(QtWarningMsg, qPrintable(kShownWarning));
    pressButton(Qt::Key_Home);
    verifyMainScreenShownAndInFront();
}

// Whatever left the main screen hidden with nothing on top of it: the charging screen, which the power supply brings
// up and a tap closes, returns to it shown.
void testScreenStack::theChargingScreenReturnsToAShownMainScreen() {
    mainScreen()->setState(QStringLiteral("hidden"));
    QTRY_COMPARE(mainScreen()->opacity(), 0.0);

    BatteryStub::s_current->setPowerSupply(true);
    QTRY_VERIFY(chargingScreen());
    QTRY_VERIFY(owner() && owner() != mainScreen());
    // fully faded in
    QTest::qWait(600);

    QTest::ignoreMessage(QtWarningMsg, qPrintable(kShownWarning));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, QPoint(240, 425));
    QTRY_VERIFY(!chargingScreen());
    verifyMainScreenShownAndInFront();
}

// a held DPAD_MIDDLE or POWER runs the button entity once, not with every auto-repeat
void testScreenStack::aHeldKeyOnAControlScreenActsOnce() {
    QVERIFY(openEntityScreen(entity));
    QSignalSpy commands(entity, &uc::ui::entity::Base::command);

    holdButton(Qt::Key_Return, 3);
    QCOMPARE(commands.count(), 1);
    holdButton(Qt::Key_PowerOff, 3);
    QCOMPARE(commands.count(), 2);
}

void testScreenStack::mediaPlayerScreen_heldKeys_data() {
    QTest::addColumn<QString>("screen");

    for (const char *screen : {"Receiver", "Set_top_box", "Speaker", "Streaming_box", "Tv"}) {
        QTest::newRow(screen) << QStringLiteral("qrc:/components/entities/media_player/deviceclass/%1.qml")
                                     .arg(QString::fromLatin1(screen));
    }
}

// the screens of a media player forward their buttons to the player, also when its features arrive after they opened
void testScreenStack::mediaPlayerScreen_heldKeys() {
    QFETCH(QString, screen);

    MediaPlayer    *player = createPlayer({});
    CommandRecorder commands(player);
    QQuickItem     *item = openEntityScreen(player, screen);
    QVERIFY(item);
    player->updateFeatures<uc::ui::entity::MediaPlayerFeatures::Enum>({QStringLiteral("on_off"), QStringLiteral("dpad"),
                                                                       QStringLiteral("context_menu"),
                                                                       QStringLiteral("fast_forward")});

    const auto tap = [](const char *command) { return Sent(QString::fromLatin1(command), QVariantMap()); };
    const auto press = [](const char *command) {
        return Sent(heldCmd(QString::fromLatin1(command)), QVariantMap{{QStringLiteral("press"), true}});
    };
    const auto stop = [](const char *command) {
        return Sent(heldCmd(QStringLiteral("media_player.stop_send")),
                    QVariantMap{{QStringLiteral("command"), QString::fromLatin1(command)}});
    };

    holdButton(Qt::Key_Down, 1);
    QCOMPARE(commands.take(), (QList<Sent>{press("media_player.cursor_down"), stop("media_player.cursor_down")}));
    holdButton(Qt::Key_VolumeMute, 2);
    QCOMPARE(commands.take(), QList<Sent>{tap("media_player.mute_toggle")});
    // NEXT repeats as fast-forward, and not as a skip
    holdButton(Qt::Key_AudioForward, 1);
    QCOMPARE(commands.take(), (QList<Sent>{press("media_player.fast_forward"), stop("media_player.fast_forward")}));
    holdButton(Qt::Key_AudioRewind, 2);
    QCOMPARE(commands.take(), QList<Sent>{tap("media_player.previous")});
    // a tap of a button with a long press
    pressButton(Qt::Key_Return);
    QCOMPARE(commands.take(), QList<Sent>{tap("media_player.cursor_enter")});
    // POWER acts once, at its release
    sendKey(QEvent::KeyPress, Qt::Key_PowerOff);
    sendKey(QEvent::KeyPress, Qt::Key_PowerOff, true);
    QCOMPARE(commands.take(), QList<Sent>());
    sendKey(QEvent::KeyRelease, Qt::Key_PowerOff);
    QCOMPARE(commands.take(), QList<Sent>{tap("media_player.off")});

    // the screen closes during a hold
    sendKey(QEvent::KeyPress, Qt::Key_VolumeUp);
    sendKey(QEvent::KeyPress, Qt::Key_VolumeUp, true);
    QCOMPARE(commands.take(), QList<Sent>{press("media_player.volume_up")});
    QVERIFY(QMetaObject::invokeMethod(item, "close"));
    QCOMPARE(commands.take(), QList<Sent>{stop("media_player.volume_up")});
}

// the screen of a remote without press_and_hold and without `send`
void testScreenStack::remoteScreen_heldKeys() {
    const QString     id = QStringLiteral("remote.tv");
    const QVariantMap mapping{
        {QStringLiteral("button"), QStringLiteral("VOLUME_UP")},
        {QStringLiteral("short_press"), QVariantMap{{QStringLiteral("cmd_id"), QStringLiteral("VOL+")}}}};
    Remote *remote =
        new Remote(id, QVariantMap{{QStringLiteral("en"), id}}, QStringLiteral("en"), QString(), QString(), QString(),
                   {QStringLiteral("send_cmd")}, true, QVariantMap{{QStringLiteral("state"), QStringLiteral("ON")}},
                   QVariantMap{{QStringLiteral("button_mapping"), QVariantList{mapping}}}, QStringLiteral("test"), ui);
    QQmlEngine::setObjectOwnership(remote, QQmlEngine::CppOwnership);
    EntityControllerStub::s_entities.insert(id, remote);
    CommandRecorder commands(remote);
    QVERIFY(openEntityScreen(remote, QStringLiteral("qrc:/components/entities/remote/deviceclass/Remote.qml")));

    const QVariantMap repeat{{QStringLiteral("command"), QStringLiteral("VOL+")},
                             {QStringLiteral("repeat"), 4},
                             {QStringLiteral("press"), true}};
    holdButton(Qt::Key_VolumeUp, 1);
    QCOMPARE(commands.take(), (QList<Sent>{Sent(heldCmd(QStringLiteral("remote.send_cmd")), repeat),
                                           Sent(heldCmd(QStringLiteral("remote.stop_send")),
                                                QVariantMap{{QStringLiteral("command"), QStringLiteral("VOL+")}})}));
}

// an activity's screen sends its button mapping to the receivers
void testScreenStack::activityScreen_heldKeys() {
    MediaPlayer    *player = createPlayer({});
    CommandRecorder commands(player);
    const auto      mapping = [](const char *button, const QString &entityId, const char *command) {
        return QVariantMap{
                 {QStringLiteral("button"), QString::fromLatin1(button)},
                 {QStringLiteral("short_press"), QVariantMap{{QStringLiteral("entity_id"), entityId},
                                                             {QStringLiteral("cmd_id"), QString::fromLatin1(command)}}}};
    };
    const QVariantList buttons{mapping("CHANNEL_UP", player->getId(), "media_player.channel_up"),
                               mapping("DPAD_MIDDLE", entity->getId(), "button.push"),
                               mapping("DPAD_UP", entity->getId(), "button.push")};
    const QString      id = QStringLiteral("activity.tv");
    Activity          *watchTv = new Activity(
        id, QVariantMap{{QStringLiteral("en"), id}}, QStringLiteral("en"), QString(), QString(), QString(),
        QStringList(), true, QVariantMap{{QStringLiteral("state"), QStringLiteral("ON")}},
        QVariantMap{{QStringLiteral("button_mapping"), buttons},
                             {QStringLiteral("user_interface"), QVariantMap{{QStringLiteral("pages"), QVariantList()}}}},
        QStringLiteral("test"), ui);
    QQmlEngine::setObjectOwnership(watchTv, QQmlEngine::CppOwnership);
    EntityControllerStub::s_entities.insert(id, watchTv);
    QVERIFY(openEntityScreen(watchTv, QStringLiteral("qrc:/components/entities/activity/deviceclass/Activity.qml")));

    const QString channelUp = QStringLiteral("media_player.channel_up");
    holdButton(Qt::Key_ChannelUp, 1);
    QCOMPARE(commands.take(), (QList<Sent>{Sent(heldCmd(channelUp), QVariantMap{{QStringLiteral("press"), true}}),
                                           Sent(heldCmd(QStringLiteral("media_player.stop_send")),
                                                QVariantMap{{QStringLiteral("command"), channelUp}})}));

    const QString push = entity->getId() + QStringLiteral(" button.push");
    holdButton(Qt::Key_Return, 3);
    QCOMPARE(EntityControllerStub::s_commands, QStringList{push});
    holdButton(Qt::Key_Up, 2);
    QCOMPARE(EntityControllerStub::s_commands.size(), 4);
}

// a video stream widget doesn't play below an entity that was opened from the activity's menu
void testScreenStack::activityScreen_videoStreamWidgetBelowAnEntity() {
    const QVariantMap item{
        {QStringLiteral("type"), QStringLiteral("video_stream")},
        {QStringLiteral("location"), QVariantMap{{QStringLiteral("x"), 0}, {QStringLiteral("y"), 0}}},
        {QStringLiteral("video_stream"), QVariantMap{{QStringLiteral("entity_id"), QStringLiteral("cam.main.1")}}}};
    const QVariantMap page{{QStringLiteral("page_id"), QStringLiteral("main")},
                           {QStringLiteral("items"), QVariantList{item}}};
    const QString     id = QStringLiteral("activity.cam");
    Activity         *watchCamera = new Activity(
        id, QVariantMap{{QStringLiteral("en"), id}}, QStringLiteral("en"), QString(), QString(), QString(),
        QStringList(), true, QVariantMap{{QStringLiteral("state"), QStringLiteral("ON")}},
        QVariantMap{
            {QStringLiteral("user_interface"), QVariantMap{{QStringLiteral("pages"), QVariantList{page}}}}},
        QStringLiteral("test"), ui);
    QQmlEngine::setObjectOwnership(watchCamera, QQmlEngine::CppOwnership);
    EntityControllerStub::s_entities.insert(id, watchCamera);
    QQuickItem *screen =
        openEntityScreen(watchCamera, QStringLiteral("qrc:/components/entities/activity/deviceclass/Activity.qml"));
    QVERIFY(screen);
    const auto widgetPlays = [screen]() {
        std::function<QQuickItem *(QQuickItem *)> find = [&find](QQuickItem *parent) -> QQuickItem * {
            if (QString::fromLatin1(parent->metaObject()->className()).startsWith("VideoStreamWidget_QMLTYPE")) {
                return parent;
            }
            for (QQuickItem *child : parent->childItems()) {
                if (QQuickItem *found = find(child)) {
                    return found;
                }
            }
            return nullptr;
        };
        QQuickItem *widget = find(screen);
        return widget ? widget->property("pageShown") : QVariant();
    };
    QTRY_COMPARE(widgetPlays(), QVariant(true));

    QQuickItem *top = openScreenOnTop();
    QVERIFY(top);
    QCOMPARE(widgetPlays(), QVariant(false));
    closeScreen(top, false);
    QTRY_COMPARE(widgetPlays(), QVariant(true));
}

// the bar sends the buttons of a media player's entry to the player, which decides what a held one sends
void testScreenStack::activityBar_mediaPlayer() {
    MediaPlayer    *player = createPlayer({QStringLiteral("volume_up_down")});
    CommandRecorder commands(player);
    showActivityBar(player->getId());

    const Sent        volumeUp(QStringLiteral("media_player.volume_up"), QVariantMap());
    const QVariantMap press{{QStringLiteral("press"), true}};
    const QVariantMap stopped{{QStringLiteral("command"), volumeUp.first}};
    const Sent        repeat(heldCmd(volumeUp.first), press);
    const Sent        stop(heldCmd(QStringLiteral("media_player.stop_send")), stopped);

    holdButton(Qt::Key_VolumeUp, 2);
    QCOMPARE(commands.take(), (QList<Sent>{repeat, repeat, stop}));
    pressButton(Qt::Key_VolumeUp);
    QCOMPARE(commands.take(), QList<Sent>{volumeUp});
    holdButton(Qt::Key_VolumeMute, 2);
    QCOMPARE(commands.take(), QList<Sent>{Sent(QStringLiteral("media_player.mute_toggle"), QVariantMap())});

    player->updateFeatures<uc::ui::entity::MediaPlayerFeatures::Enum>({QStringLiteral("press_and_hold")});
    sendKey(QEvent::KeyPress, Qt::Key_VolumeUp);
    QCOMPARE(commands.take(), QList<Sent>());
    sendKey(QEvent::KeyRelease, Qt::Key_VolumeUp);
    QCOMPARE(commands.take(), QList<Sent>{volumeUp});
    holdButton(Qt::Key_VolumeUp, 2);
    QCOMPARE(commands.take(), (QList<Sent>{repeat, repeat, stop}));
}

// an activity's entry sends the activity's short-press command of the button to its receiver
void testScreenStack::activityBar_activityMapping() {
    MediaPlayer    *player = createPlayer({QStringLiteral("press_and_hold")});
    CommandRecorder commands(player);

    const auto mapping = [](const char *button, const QString &entityId, const char *command) {
        return QVariantMap{
            {QStringLiteral("button"), QString::fromLatin1(button)},
            {QStringLiteral("short_press"), QVariantMap{{QStringLiteral("entity_id"), entityId},
                                                        {QStringLiteral("cmd_id"), QString::fromLatin1(command)}}}};
    };
    const QVariantList buttons{mapping("VOLUME_DOWN", player->getId(), "media_player.volume_down"),
                               mapping("VOLUME_UP", entity->getId(), "button.push"),
                               mapping("PLAY", entity->getId(), "button.push")};
    const QString      id = QStringLiteral("activity.tv");
    Activity           watchTv(
        id, QVariantMap{{QStringLiteral("en"), id}}, QStringLiteral("en"), QString(), QString(), QString(),
        QStringList(), true, QVariantMap{{QStringLiteral("state"), QStringLiteral("ON")}},
        QVariantMap{{QStringLiteral("button_mapping"), buttons},
                              {QStringLiteral("user_interface"), QVariantMap{{QStringLiteral("pages"), QVariantList()}}}},
        QStringLiteral("test"), nullptr);
    QQmlEngine::setObjectOwnership(&watchTv, QQmlEngine::CppOwnership);
    EntityControllerStub::s_entities.insert(id, &watchTv);
    showActivityBar(id);

    const QString volumeDown = QStringLiteral("media_player.volume_down");
    pressButton(Qt::Key_VolumeDown);
    QCOMPARE(commands.take(), QList<Sent>{Sent(volumeDown, QVariantMap())});
    holdButton(Qt::Key_VolumeDown, 1);
    QCOMPARE(commands.take(), (QList<Sent>{Sent(heldCmd(volumeDown), QVariantMap{{QStringLiteral("press"), true}}),
                                           Sent(heldCmd(QStringLiteral("media_player.stop_send")),
                                                QVariantMap{{QStringLiteral("command"), volumeDown}})}));

    // another entity type: only the volume button repeats the command
    const QString push = entity->getId() + QStringLiteral(" button.push");
    holdButton(Qt::Key_MediaTogglePlayPause, 3);
    QCOMPARE(EntityControllerStub::s_commands, QStringList{push});
    EntityControllerStub::s_commands.clear();
    holdButton(Qt::Key_VolumeUp, 2);
    QCOMPARE(EntityControllerStub::s_commands, (QStringList{push, push, push}));
    // a button without a mapping
    holdButton(Qt::Key_VolumeMute, 1);
    QCOMPARE(EntityControllerStub::s_commands.size(), 3);

    // the page goes before the activity
    ui->pageModel()->clear();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    EntityControllerStub::s_entities.remove(id);
}

// a screen that takes the input while a button is held: its release doesn't reach the bar any more
void testScreenStack::activityBar_losingTheInputEndsTheHold() {
    MediaPlayer    *player = createPlayer({QStringLiteral("press_and_hold")});
    CommandRecorder commands(player);
    showActivityBar(player->getId());

    sendKey(QEvent::KeyPress, Qt::Key_VolumeUp);
    sendKey(QEvent::KeyPress, Qt::Key_VolumeUp, true);
    commands.take();

    QVERIFY(openEntityScreen(entity));
    const Sent stop(heldCmd(QStringLiteral("media_player.stop_send")),
                    QVariantMap{{QStringLiteral("command"), QStringLiteral("media_player.volume_up")}});
    QCOMPARE(commands.take(), QList<Sent>{stop});

    sendKey(QEvent::KeyPress, Qt::Key_VolumeUp, true);
    sendKey(QEvent::KeyRelease, Qt::Key_VolumeUp);
    QCOMPARE(commands.take(), QList<Sent>());
}

int main(int argc, char *argv[]) {
    // a build host has no OpenGL context for the offscreen platform
    if (qEnvironmentVariableIsEmpty("QT_QUICK_BACKEND")) {
        qputenv("QT_QUICK_BACKEND", QByteArray("software"));
    }
    // main.qml's on-screen keyboard, as on the device
    qputenv("QT_IM_MODULE", QByteArray("qtvirtualkeyboard"));
    QGuiApplication app(argc, argv);

    qmlRegisterSingletonType<HapticStub>("Haptic", 1, 0, "Haptic", &singleton<HapticStub>);
    qmlRegisterSingletonType<ConfigStub>("Config", 1, 0, "Config", &singleton<ConfigStub>);
    qmlRegisterSingletonType<WifiStub>("Wifi", 1, 0, "Wifi", &singleton<WifiStub>);
    qmlRegisterUncreatableType<EnumStub>("Wifi.SignalStrength", 1, 0, "SignalStrength", "Enum is not a type");
    qmlRegisterSingletonType<BatteryStub>("Battery", 1, 0, "Battery", &BatteryStub::qmlInstance);
    qmlRegisterSingletonType<PowerStub>("Power", 1, 0, "Power", &singleton<PowerStub>);
    qmlRegisterUncreatableType<EnumStub>("Power.Modes", 1, 0, "PowerModes", "Enum is not a type");
    qmlRegisterSingletonType<SoundEffectsStub>("SoundEffects", 1, 0, "SoundEffects", &singleton<SoundEffectsStub>);
    qmlRegisterSingletonType<SoftwareUpdateStub>("SoftwareUpdate", 1, 0, "SoftwareUpdate",
                                                 &singleton<SoftwareUpdateStub>);
    qmlRegisterSingletonType<EmptyStub>("HwInfo", 1, 0, "HwInfo", &singleton<EmptyStub>);
    qmlRegisterSingletonType<EmptyStub>("Voice", 1, 0, "Voice", &singleton<EmptyStub>);
    qmlRegisterSingletonType<EntityControllerStub>("Entity.Controller", 1, 0, "EntityController",
                                                   &EntityControllerStub::qmlInstance);
    qmlRegisterUncreatableType<uc::ui::entity::Base>("Entity.Controller", 1, 0, "EntityTypes", "Enum is not a type");
    qmlRegisterSingletonType<WebViewControllerStub>("WebView.Controller", 1, 0, "WebViewController",
                                                    &singleton<WebViewControllerStub>);
    qmlRegisterUncreatableType<uc::ui::entity::ButtonStates>("Entity.Button", 1, 0, "ButtonStates",
                                                             "Enum is not a type");
    // imported by the screens: the page delegates of the main screen (Page.qml), the screens of the entities, the
    // activity loading screen, the volume overlay
    qmlRegisterUncreatableType<uc::ui::entity::MediaPlayerFeatures>("Entity.MediaPlayer", 1, 0, "MediaPlayerFeatures",
                                                                    "Enum is not a type");
    qmlRegisterUncreatableType<uc::ui::entity::MediaPlayerStates>("Entity.MediaPlayer", 1, 0, "MediaPlayerStates",
                                                                  "Enum is not a type");
    qmlRegisterUncreatableType<uc::ui::entity::MediaPlayerRepeatMode>("Entity.MediaPlayer", 1, 0,
                                                                      "MediaPlayerRepeatMode", "Enum is not a type");
    qmlRegisterUncreatableType<uc::ui::entity::MediaClass>("Entity.MediaPlayer", 1, 0, "MediaClass",
                                                           "Enum is not a type");
    qmlRegisterUncreatableType<uc::ui::entity::MediaContentType>("Entity.MediaPlayer", 1, 0, "MediaContentType",
                                                                 "Enum is not a type");
    qmlRegisterUncreatableType<uc::ui::entity::MediaPlayAction>("Entity.MediaPlayer", 1, 0, "MediaPlayAction",
                                                                "Enum is not a type");
    qmlRegisterUncreatableType<uc::ui::entity::RemoteStates>("Entity.Remote", 1, 0, "RemoteStates",
                                                             "Enum is not a type");
    qmlRegisterUncreatableType<uc::ui::entity::RemoteFeatures>("Entity.Remote", 1, 0, "RemoteFeatures",
                                                               "Enum is not a type");
    qmlRegisterUncreatableType<uc::ui::entity::ActivityStates>("Entity.Activity", 1, 0, "ActivityStates",
                                                               "Enum is not a type");
    qmlRegisterSingletonType<EmptyStub>("ColorWheel", 1, 0, "ColorWheel", &singleton<EmptyStub>);
    qmlRegisterUncreatableType<EnumStub>("Entity.Macro", 1, 0, "MacroStates", "Enum is not a type");
    qmlRegisterUncreatableType<EnumStub>("Entity.Cover", 1, 0, "CoverStates", "Enum is not a type");
    qmlRegisterUncreatableType<EnumStub>("Entity.Light", 1, 0, "LightStates", "Enum is not a type");
    qmlRegisterUncreatableType<EnumStub>("SequenceStep.Type", 1, 0, "SequenceStep", "Enum is not a type");
    qmlRegisterSingletonType<EmptyStub>("Group.Controller", 1, 0, "GroupController", &singleton<EmptyStub>);
    qmlRegisterSingletonType<IntegrationControllerStub>("Integration.Controller", 1, 0, "IntegrationController",
                                                        &singleton<IntegrationControllerStub>);
    qmlRegisterSingletonType<DockControllerStub>("Dock.Controller", 1, 0, "DockController",
                                                 &singleton<DockControllerStub>);

    testScreenStack test;
    QTEST_SET_MAIN_SOURCE_PATH
    return QTest::qExec(&test, argc, argv);
}

#include "test_screen_stack.moc"

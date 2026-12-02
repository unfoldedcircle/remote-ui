// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

// The real NumberWidget.qml in stepper mode with a real entity::Number and stubs for the rest: a tap on the
// increment or decrement button sends the command, with the widget's own step when it has one.
//
// Regression (#98): the widget declared a property and a function both named `step`. The property shadowed the
// function, so a tap called a number: a TypeError in the log and no command for the integration driver.

#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtTest>
#include <algorithm>

#include "ui/colors.h"
#include "ui/entity/entity.h"
#include "ui/entity/number.h"
#include "ui/fonts.h"

using uc::ui::Colors;
using uc::ui::Fonts;
using uc::ui::entity::Base;
using uc::ui::entity::Number;

namespace {

// The `ui` context property as far as the widget uses it (uiController.h)
class UiStub : public QObject {
    Q_OBJECT
    Q_PROPERTY(int cornerRadiusSmall READ cornerRadiusSmall CONSTANT)
    Q_PROPERTY(double disabledOpacity READ opacity CONSTANT)
    Q_PROPERTY(int unavailableMarkSize READ unavailableMarkSize CONSTANT)
    Q_PROPERTY(double unavailableOpacity READ opacity CONSTANT)
    Q_PROPERTY(double unavailableLabelOpacity READ opacity CONSTANT)

 public:
    int    cornerRadiusSmall() const { return 10; }
    int    unavailableMarkSize() const { return 30; }
    double opacity() const { return 0.5; }

    Q_INVOKABLE void createNotification(const QString& message, bool warning = false) {
        Q_UNUSED(warning)
        notifications.append(message);
    }

    QStringList notifications;
};

// `resource` (resources.h): no icon files
class ResourceStub : public QObject {
    Q_OBJECT
 public:
    Q_INVOKABLE QString getIcon(const QString&, const QString& = QString()) { return QString(); }
    Q_INVOKABLE QSize   getIconSize(const QString&, int, int) { return QSize(-1, -1); }
    Q_INVOKABLE QString getIconPlaceholder() { return QString(); }
};

class HapticStub : public QObject {
    Q_OBJECT
 public:
    enum Effects { Click = 0, Buzz = 1, Error = 2, Bump = 3 };
    Q_ENUM(Effects)

    Q_INVOKABLE void play(int) {}
};

// Entity.Controller: the widget gets its entity and asks whether it may command it
class EntityControllerStub : public QObject {
    Q_OBJECT

 public:
    Q_INVOKABLE QObject* get(const QString& id) { return s_entities.value(id); }
    Q_INVOKABLE bool     mayCommandEntity(bool entityAvailable) const { return entityAvailable; }

    // the entities of the current test, owned by the test
    static QHash<QString, QObject*> s_entities;

 signals:
    void entityLoaded(bool success, QString entityId);
};

QHash<QString, QObject*> EntityControllerStub::s_entities;

// the types of a module that the slider widget imports, but that a stepper does not use
class EmptyStub : public QObject {
    Q_OBJECT
};

template <typename T>
QObject* singleton(QQmlEngine*, QJSEngine*) {
    return new T;
}

QStringList      warnings;
QtMessageHandler previousHandler = nullptr;

void messageHandler(QtMsgType type, const QMessageLogContext& context, const QString& message) {
    if (type == QtWarningMsg) {
        warnings.append(message);
    }
    previousHandler(type, context, message);
}

}  // namespace

class testNumberWidget : public QObject {
    Q_OBJECT

 private slots:
    void initTestCase();
    void cleanupTestCase();
    void init();
    void cleanup();

    void stepperButtonsSendTheCommands_data();
    void stepperButtonsSendTheCommands();

 private:
    QQuickItem* createWidget(double step);
    // the decrement and the increment button of a horizontal stepper, from left to right
    QList<QQuickItem*> stepButtons(QQuickItem* widget) const;
    void               tap(QQuickItem* item);

    QQmlEngine*   engine = nullptr;
    QQuickWindow* window = nullptr;
    UiStub        ui;
    ResourceStub  resource;
    Colors        colors;
    Fonts         fonts;
    Number*       number = nullptr;
};

void testNumberWidget::initTestCase() {
    // chained to the handler of QtTest, which handles ignoreMessage()
    previousHandler = qInstallMessageHandler(messageHandler);

    qmlRegisterSingletonType<HapticStub>("Haptic", 1, 0, "Haptic", &singleton<HapticStub>);
    qmlRegisterSingletonType<EntityControllerStub>("Entity.Controller", 1, 0, "EntityController",
                                                   &singleton<EntityControllerStub>);
    qmlRegisterUncreatableType<Base>("Entity.Controller", 1, 0, "EntityTypes", "Enum is not a type");
    // imported by SliderWidget.qml, which the widget loads for a slider
    for (const char* module : {"Entity.Light", "Entity.Cover", "Entity.Climate", "Entity.MediaPlayer"}) {
        qmlRegisterUncreatableType<EmptyStub>(module, 1, 0, "Unused", "Stub");
    }
    qmlRegisterSingletonType<EmptyStub>("SliderStyle", 1, 0, "SliderStyle", &singleton<EmptyStub>);
}

void testNumberWidget::cleanupTestCase() {
    qInstallMessageHandler(previousHandler);
}

void testNumberWidget::init() {
    warnings.clear();
    ui.notifications.clear();

    number = new Number(
        QStringLiteral("number.bass"), QVariantMap{{QStringLiteral("en"), QStringLiteral("Bass")}},
        QStringLiteral("en"), QString(), QString(), QString(), true, QVariantMap{{QStringLiteral("value"), 50}},
        QVariantMap{{QStringLiteral("min"), 0}, {QStringLiteral("max"), 100}, {QStringLiteral("step"), 1}},
        QStringLiteral("integration-1"), this);
    QQmlEngine::setObjectOwnership(number, QQmlEngine::CppOwnership);
    EntityControllerStub::s_entities.insert(number->getId(), number);

    engine = new QQmlEngine;
    engine->rootContext()->setContextProperty("ui", &ui);
    engine->rootContext()->setContextProperty("colors", &colors);
    engine->rootContext()->setContextProperty("fonts", &fonts);
    engine->rootContext()->setContextProperty("resource", &resource);

    window = new QQuickWindow;
    window->resize(400, 160);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
}

void testNumberWidget::cleanup() {
    delete window;
    window = nullptr;
    delete engine;
    engine = nullptr;
    EntityControllerStub::s_entities.clear();
    delete number;
    number = nullptr;
}

QQuickItem* testNumberWidget::createWidget(double step) {
    QQmlComponent component(engine, QUrl(QStringLiteral("qrc:/components/NumberWidget.qml")));
    if (component.isError()) {
        qWarning() << component.errors();
        return nullptr;
    }

    QObject* created =
        component.createWithInitialProperties(QVariantMap{{QStringLiteral("entityId"), number->getId()},
                                                          {QStringLiteral("displayMode"), QStringLiteral("stepper")},
                                                          {QStringLiteral("step"), step},
                                                          {QStringLiteral("width"), 400},
                                                          {QStringLiteral("height"), 160}});
    auto* widget = qobject_cast<QQuickItem*>(created);
    if (!widget) {
        delete created;
        return nullptr;
    }
    widget->setParentItem(window->contentItem());
    return widget;
}

QList<QQuickItem*> testNumberWidget::stepButtons(QQuickItem* widget) const {
    // the delegates of the Repeater are children in the item tree only
    QList<QQuickItem*> buttons;
    QList<QQuickItem*> items = widget->childItems();
    while (!items.isEmpty()) {
        QQuickItem* item = items.takeFirst();
        // the value in the middle has a hidden button as well
        if (item->isVisible() &&
            QString::fromLatin1(item->metaObject()->className()).startsWith(QLatin1String("HapticMouseArea_QMLTYPE"))) {
            buttons.append(item);
        }
        items.append(item->childItems());
    }
    std::sort(buttons.begin(), buttons.end(),
              [](QQuickItem* a, QQuickItem* b) { return a->mapToScene(QPointF()).x() < b->mapToScene(QPointF()).x(); });
    return buttons;
}

void testNumberWidget::tap(QQuickItem* item) {
    const QPoint center = item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, center);
}

void testNumberWidget::stepperButtonsSendTheCommands_data() {
    QTest::addColumn<double>("step");
    QTest::addColumn<QVariantMap>("params");

    QTest::newRow("entity step") << 0.0 << QVariantMap();
    QTest::newRow("widget step") << 5.0 << QVariantMap{{QStringLiteral("step"), 5.0}};
}

void testNumberWidget::stepperButtonsSendTheCommands() {
    QFETCH(double, step);
    QFETCH(QVariantMap, params);

    QScopedPointer<QQuickItem> widget(createWidget(step));
    QVERIFY(widget);
    QCOMPARE(widget->property("slider").toBool(), false);
    QCOMPARE(widget->property("step").toDouble(), step);

    const QList<QQuickItem*> buttons = stepButtons(widget.data());
    QCOMPARE(buttons.size(), 2);
    QTRY_VERIFY(buttons.at(0)->width() > 0 && buttons.at(1)->width() > 0);

    QSignalSpy commandSpy(number, &Base::command);
    tap(buttons.at(1));
    tap(buttons.at(0));

    QCOMPARE(warnings, QStringList());
    QCOMPARE(commandSpy.count(), 2);
    QCOMPARE(commandSpy.at(0).at(1).toString(), QStringLiteral("number.increment"));
    QCOMPARE(commandSpy.at(0).at(2).toMap(), params);
    QCOMPARE(commandSpy.at(1).at(1).toString(), QStringLiteral("number.decrement"));
    QCOMPARE(commandSpy.at(1).at(2).toMap(), params);
    QCOMPARE(ui.notifications, QStringList());
}

int main(int argc, char* argv[]) {
    // a build host has no OpenGL context for the offscreen platform
    if (qEnvironmentVariableIsEmpty("QT_QUICK_BACKEND")) {
        qputenv("QT_QUICK_BACKEND", QByteArray("software"));
    }
    QGuiApplication  app(argc, argv);
    testNumberWidget test;
    return QTest::qExec(&test, argc, argv);
}

#include "test_number_widget.moc"

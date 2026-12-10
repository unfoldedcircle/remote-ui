// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QImage>
#include <QtTest>

#include "ui/entity/colorWheel.h"
#include "ui/entity/light.h"
#include "ui/entity/switch.h"

using uc::ui::entity::ColorWheel;
using uc::ui::entity::ColorWheelDisc;

/**
 * The color wheel item of an activity page shows the color of a light and sets it with a touch. ColorWheel holds the
 * defaults of the item, whether its entity can be bound, the geometry of the wheel and the command; ColorWheelDisc
 * draws the wheel in that geometry.
 *
 * @see https://github.com/unfoldedcircle/core-api/blob/main/doc/ui-widgets.md#color-wheel
 */
class testColorWheel : public QObject {
    Q_OBJECT

 private slots:
    void config_defaults();
    void config_values();
    void config_unknownValuesFallBack();

    void support_data();
    void support();

    void state_ofALight();
    void state_colorNotReported();
    void state_withoutLight();

    void pick_data();
    void pick();
    void position_isTheInverseOfPick();
    void position_clampsTheSaturation();

    void color_isAtFullBrightness();
    void command_sendsHueAndSaturationOnly();

    void disc_isDrawnInTheGeometryOfTheWheel();

 private:
    // a light with the features and attributes, owned by the test object
    uc::ui::entity::Light* makeLight(const QStringList& features, const QVariantMap& attributes = QVariantMap());
};

uc::ui::entity::Light* testColorWheel::makeLight(const QStringList& features, const QVariantMap& attributes) {
    QVariantMap name;
    name.insert(QStringLiteral("en"), QStringLiteral("Ceiling"));
    return new uc::ui::entity::Light(QStringLiteral("light-1"), name, "en", QString(), QString(), QString(), features,
                                     true, attributes, QVariantMap(), QStringLiteral("integration-1"), this);
}

void testColorWheel::config_defaults() {
    QVariantMap item;
    item.insert(QStringLiteral("entity_id"), QStringLiteral("hass.main.light.living_room"));

    const QVariantMap config = ColorWheel::config(item);
    QCOMPARE(config.value(QStringLiteral("entityId")).toString(), QStringLiteral("hass.main.light.living_room"));
    QCOMPARE(config.value(QStringLiteral("showName")).toBool(), false);
    QCOMPARE(config.value(QStringLiteral("labelPosition")).toString(), QStringLiteral("top"));
    QCOMPARE(config.value(QStringLiteral("updateMode")).toString(), QStringLiteral("on_release"));
}

void testColorWheel::config_values() {
    QVariantMap item;
    item.insert(QStringLiteral("entity_id"), QStringLiteral("light-1"));
    item.insert(QStringLiteral("show_name"), true);
    item.insert(QStringLiteral("label_position"), QStringLiteral("bottom"));
    item.insert(QStringLiteral("update_mode"), QStringLiteral("live"));

    const QVariantMap config = ColorWheel::config(item);
    QCOMPARE(config.value(QStringLiteral("showName")).toBool(), true);
    QCOMPARE(config.value(QStringLiteral("labelPosition")).toString(), QStringLiteral("bottom"));
    QCOMPARE(config.value(QStringLiteral("updateMode")).toString(), QStringLiteral("live"));
}

/**
 * A value the UI does not know is the default (ADR 0018): a newer core may add label positions or update modes.
 */
void testColorWheel::config_unknownValuesFallBack() {
    QVariantMap item;
    item.insert(QStringLiteral("entity_id"), QStringLiteral("light-1"));
    item.insert(QStringLiteral("show_name"), QStringLiteral("true"));
    item.insert(QStringLiteral("label_position"), QStringLiteral("left"));
    item.insert(QStringLiteral("update_mode"), QStringLiteral("on_change"));

    const QVariantMap config = ColorWheel::config(item);
    QCOMPARE(config.value(QStringLiteral("showName")).toBool(), false);
    QCOMPARE(config.value(QStringLiteral("labelPosition")).toString(), QStringLiteral("top"));
    QCOMPARE(config.value(QStringLiteral("updateMode")).toString(), QStringLiteral("on_release"));
}

void testColorWheel::support_data() {
    QTest::addColumn<QStringList>("features");
    QTest::addColumn<int>("support");

    QTest::newRow("color") << QStringList{"on_off", "dim", "color"} << int(ColorWheel::Supported);
    // e.g. the light lost the feature after the page was saved
    QTest::newRow("without color") << QStringList{"on_off", "dim", "color_temperature"} << int(ColorWheel::Unsupported);
    QTest::newRow("features not loaded") << QStringList() << int(ColorWheel::FeaturesUnknown);
}

void testColorWheel::support() {
    QFETCH(QStringList, features);
    QFETCH(int, support);

    QCOMPARE(ColorWheel::support(makeLight(features)), support);
}

void testColorWheel::state_ofALight() {
    QVariantMap attributes;
    attributes.insert(QStringLiteral("state"), QStringLiteral("ON"));
    attributes.insert(QStringLiteral("hue"), 120);
    attributes.insert(QStringLiteral("saturation"), 200);
    attributes.insert(QStringLiteral("brightness"), 30);
    auto light = makeLight(QStringList{"on_off", "color"}, attributes);

    QVariantMap state = ColorWheel::state(light);
    QCOMPARE(state.value(QStringLiteral("on")).toBool(), true);
    QCOMPARE(state.value(QStringLiteral("known")).toBool(), true);
    QCOMPARE(state.value(QStringLiteral("hue")).toInt(), 120);
    QCOMPARE(state.value(QStringLiteral("saturation")).toInt(), 200);

    // the white of saturation 0 keeps a hue of 0, not the -1 of an achromatic QColor
    light->updateAttribute(QStringLiteral("Saturation"), 0);
    light->updateAttribute(QStringLiteral("State"), QStringLiteral("OFF"));
    state = ColorWheel::state(light);
    QCOMPARE(state.value(QStringLiteral("on")).toBool(), false);
    QCOMPARE(state.value(QStringLiteral("saturation")).toInt(), 0);
    QVERIFY(state.value(QStringLiteral("hue")).toInt() >= 0);
}

void testColorWheel::state_colorNotReported() {
    QVariantMap attributes;
    attributes.insert(QStringLiteral("state"), QStringLiteral("ON"));
    attributes.insert(QStringLiteral("hue"), 120);
    auto light = makeLight(QStringList{"on_off", "color"}, attributes);

    QCOMPARE(ColorWheel::state(light).value(QStringLiteral("known")).toBool(), false);

    light->updateAttribute(QStringLiteral("Saturation"), 50);
    QCOMPARE(ColorWheel::state(light).value(QStringLiteral("known")).toBool(), true);
}

void testColorWheel::state_withoutLight() {
    QVariantMap name;
    name.insert(QStringLiteral("en"), QStringLiteral("Switch"));
    QVariantMap attributes;
    attributes.insert(QStringLiteral("state"), QStringLiteral("ON"));
    auto entity = new uc::ui::entity::Switch(QStringLiteral("switch-1"), name, "en", QString(), QString(), QString(),
                                             QStringList{"on_off"}, true, attributes, QVariantMap(),
                                             QStringLiteral("integration-1"), this);

    QCOMPARE(ColorWheel::support(entity), int(ColorWheel::Unsupported));
    QCOMPARE(ColorWheel::support(nullptr), int(ColorWheel::Unsupported));

    for (QObject* object : {static_cast<QObject*>(entity), static_cast<QObject*>(nullptr)}) {
        const QVariantMap state = ColorWheel::state(object);
        QCOMPARE(state.value(QStringLiteral("on")).toBool(), false);
        QCOMPARE(state.value(QStringLiteral("known")).toBool(), false);
    }
}

void testColorWheel::pick_data() {
    QTest::addColumn<qreal>("dx");
    QTest::addColumn<qreal>("dy");
    QTest::addColumn<int>("hue");
    QTest::addColumn<int>("saturation");

    // radius 100; the screen's y axis points down. Red at the top, the hue growing counter-clockwise.
    QTest::newRow("top") << 0.0 << -100.0 << 0 << 255;
    QTest::newRow("left") << -100.0 << 0.0 << 90 << 255;
    QTest::newRow("bottom") << 0.0 << 100.0 << 180 << 255;
    QTest::newRow("right") << 100.0 << 0.0 << 270 << 255;
    QTest::newRow("just right of the top") << 1.0 << -100.0 << 359 << 255;
    QTest::newRow("centre") << 0.0 << 0.0 << 0 << 0;
    QTest::newRow("half way to the left") << -50.0 << 0.0 << 90 << 128;
    // the nearest color on the rim
    QTest::newRow("outside the rim") << 0.0 << 140.0 << 180 << 255;
    QTest::newRow("corner of the square") << -100.0 << -100.0 << 45 << 255;
}

void testColorWheel::pick() {
    QFETCH(qreal, dx);
    QFETCH(qreal, dy);
    QFETCH(int, hue);
    QFETCH(int, saturation);

    const QVariantMap picked = ColorWheel::pick(dx, dy, 100);
    QCOMPARE(picked.value(QStringLiteral("hue")).toInt(), hue);
    QCOMPARE(picked.value(QStringLiteral("saturation")).toInt(), saturation);
}

/**
 * The knob is placed from hue and saturation directly. Picking at the knob must give the same color back, so the
 * knob doesn't move when the entity confirms a picked color.
 */
void testColorWheel::position_isTheInverseOfPick() {
    const qreal radius = 106;
    for (int saturation : {1, 64, 128, 200, 255}) {
        for (int hue = 0; hue < 360; ++hue) {
            const QPointF     at = ColorWheel::position(hue, saturation, radius);
            const QVariantMap picked = ColorWheel::pick(at.x(), at.y(), radius);
            QCOMPARE(picked.value(QStringLiteral("hue")).toInt(), hue);
            QCOMPARE(picked.value(QStringLiteral("saturation")).toInt(), saturation);
        }
    }

    QCOMPARE(ColorWheel::position(0, 255, 100), QPointF(0, -100));
    QCOMPARE(ColorWheel::position(123, 0, 100), QPointF(0, 0));
}

void testColorWheel::position_clampsTheSaturation() {
    QCOMPARE(ColorWheel::position(180, 400, 100), QPointF(0, 100));
    QCOMPARE(ColorWheel::position(180, -5, 100), QPointF(0, 0));
}

void testColorWheel::color_isAtFullBrightness() {
    QCOMPARE(ColorWheel::color(0, 255).rgb(), QColor(255, 0, 0).rgb());
    QCOMPARE(ColorWheel::color(120, 255).rgb(), QColor(0, 255, 0).rgb());
    QCOMPARE(ColorWheel::color(240, 0).rgb(), QColor(255, 255, 255).rgb());
    // the hue 360 of the light entity is red
    QCOMPARE(ColorWheel::color(360, 255).rgb(), QColor(255, 0, 0).rgb());
}

void testColorWheel::command_sendsHueAndSaturationOnly() {
    const QVariantMap command = ColorWheel::command(200, 128);
    QCOMPARE(command.value(QStringLiteral("command")).toString(), QStringLiteral("light.on"));

    const QVariantMap params = command.value(QStringLiteral("params")).toMap();
    QCOMPARE(params.size(), 2);
    QCOMPARE(params.value(QStringLiteral("hue")).toInt(), 200);
    QCOMPARE(params.value(QStringLiteral("saturation")).toInt(), 128);

    const QVariantMap clamped = ColorWheel::command(400, 300).value(QStringLiteral("params")).toMap();
    QCOMPARE(clamped.value(QStringLiteral("hue")).toInt(), 360);
    QCOMPARE(clamped.value(QStringLiteral("saturation")).toInt(), 255);
}

/**
 * The drawn wheel and the computed geometry must agree: the knob shows the color that lies under it.
 */
void testColorWheel::disc_isDrawnInTheGeometryOfTheWheel() {
    const int      size = 301;
    const qreal    radius = size / 2.0;
    ColorWheelDisc disc;
    disc.setWidth(size);
    disc.setHeight(size);

    QImage image(size, size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    {
        QPainter painter(&image);
        disc.paint(&painter);
    }

    const int tolerance = 12;
    for (int saturation : {255, 200, 128, 40, 0}) {
        for (int hue = 0; hue < 360; hue += 15) {
            // a little inside the rim, which is anti-aliased
            const QPointF at = ColorWheel::position(hue, saturation, radius - 4);
            const QColor  drawn = image.pixelColor(qRound(radius + at.x()), qRound(radius + at.y()));
            const QColor  expected = ColorWheel::color(hue, qRound(saturation * (radius - 4) / radius));

            const QString where = QStringLiteral("hue %1, saturation %2: drawn %3, expected %4")
                                      .arg(hue)
                                      .arg(saturation)
                                      .arg(drawn.name(), expected.name());
            QVERIFY2(qAbs(drawn.red() - expected.red()) <= tolerance, qPrintable(where));
            QVERIFY2(qAbs(drawn.green() - expected.green()) <= tolerance, qPrintable(where));
            QVERIFY2(qAbs(drawn.blue() - expected.blue()) <= tolerance, qPrintable(where));
            QCOMPARE(drawn.alpha(), 255);
        }
    }

    // outside the wheel nothing is drawn
    QCOMPARE(image.pixelColor(2, 2).alpha(), 0);
}

QTEST_MAIN(testColorWheel)

#include "test_color_wheel.moc"

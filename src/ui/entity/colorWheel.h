// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QColor>
#include <QObject>
#include <QPainter>
#include <QPointF>
#include <QQuickPaintedItem>
#include <QString>
#include <QVariantMap>

namespace uc {
namespace ui {
namespace entity {

/**
 * The color wheel item of an activity page (ColorWheelWidget.qml): its configuration, whether its entity can be
 * bound, the geometry of the wheel and the command that sets a color.
 *
 * The geometry is the one of the light detail page (LightColorWheel): red at the top, the hue growing
 * counter-clockwise, white in the centre (saturation 0) and full saturation at the rim (255). Hue and saturation are
 * the units of the light entity: hue 0..359, saturation 0..255. The class holds no state.
 *
 * @see https://github.com/unfoldedcircle/core-api/blob/main/doc/ui-widgets.md#color-wheel
 */
class ColorWheel : public QObject {
    Q_OBJECT

 public:
    enum Support {
        Unsupported,
        Supported,
        // the entity's features are not loaded yet: fetch the entity, then ask again
        FeaturesUnknown
    };
    Q_ENUM(Support)

    explicit ColorWheel(QObject* parent = nullptr);

    /**
     * @brief The settings of a color wheel item with their defaults.
     * @param colorWheel the `color_wheel` object of the item
     * @return `entityId`, `showName` (true only for a boolean true), `labelPosition` (`top`, or `bottom` when set so)
     * and `updateMode` (`on_release`, or `live` when set so)
     */
    Q_INVOKABLE static QVariantMap config(const QVariantMap& colorWheel);

    /**
     * @brief Whether the entity is a light with the color feature.
     * @param entity a uc::ui::entity::Base, nullptr is unsupported
     * @return a Support value
     */
    Q_INVOKABLE static int support(QObject* entity);

    /**
     * @brief The color and the state of a light as the wheel shows them.
     * @param entity a light, any other entity or nullptr is off with an unknown color
     * @return `on` (the light is On), `known` (it reported both hue and saturation), `hue` 0..359 and `saturation`
     * 0..255
     */
    Q_INVOKABLE static QVariantMap state(QObject* entity);

    /**
     * @brief The color picked at a point, relative to the centre of the wheel. A point outside the rim picks the
     * nearest color on the rim.
     * @return `hue` 0..359 and `saturation` 0..255
     */
    Q_INVOKABLE static QVariantMap pick(qreal dx, qreal dy, qreal radius);

    /**
     * @brief The point of a color, relative to the centre of the wheel. Values out of range are clamped.
     */
    Q_INVOKABLE static QPointF position(int hue, int saturation, qreal radius);

    /**
     * @brief The color shown for a hue and saturation, at full brightness.
     */
    Q_INVOKABLE static QColor color(int hue, int saturation);

    /**
     * @brief The command that sets the color of a light: `on` with `hue` and `saturation`, without brightness.
     * @return `command` with the entity type prefix as the entity controller takes it (`light.on`) and `params`
     */
    Q_INVOKABLE static QVariantMap command(int hue, int saturation);
};

/**
 * The hue and saturation disc of the color wheel item, in the geometry of ColorWheel. Drawn with two gradients and
 * cached by the scene graph: it is painted again only when its size changes, not when its opacity does.
 */
class ColorWheelDisc : public QQuickPaintedItem {
    Q_OBJECT

 public:
    explicit ColorWheelDisc(QQuickItem* parent = nullptr);

    void paint(QPainter* painter) override;

 protected:
    void geometryChanged(const QRectF& newGeometry, const QRectF& oldGeometry) override;
};

}  // namespace entity
}  // namespace ui
}  // namespace uc

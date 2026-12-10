// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "colorWheel.h"

#include <QConicalGradient>
#include <QRadialGradient>
#include <QtMath>

#include "entity.h"
#include "light.h"

namespace uc {
namespace ui {
namespace entity {

namespace {

const int HUE_MAX = 360;
const int SATURATION_MAX = 255;

// The angle of a hue in degrees, counter-clockwise from 3 o'clock as Qt measures it: hue 0 is at the top
qreal angleOf(int hue) {
    return 90.0 + hue;
}

}  // namespace

ColorWheel::ColorWheel(QObject* parent) : QObject(parent) {}

QVariantMap ColorWheel::config(const QVariantMap& colorWheel) {
    const QVariant showName = colorWheel.value(QStringLiteral("show_name"));

    QVariantMap result;
    result.insert(QStringLiteral("entityId"), colorWheel.value(QStringLiteral("entity_id")).toString());
    result.insert(QStringLiteral("showName"), showName.type() == QVariant::Bool && showName.toBool());
    result.insert(QStringLiteral("labelPosition"),
                  colorWheel.value(QStringLiteral("label_position")).toString() == QStringLiteral("bottom")
                      ? QStringLiteral("bottom")
                      : QStringLiteral("top"));
    result.insert(QStringLiteral("updateMode"),
                  colorWheel.value(QStringLiteral("update_mode")).toString() == QStringLiteral("live")
                      ? QStringLiteral("live")
                      : QStringLiteral("on_release"));
    return result;
}

int ColorWheel::support(QObject* entity) {
    auto base = qobject_cast<Base*>(entity);
    if (!base || base->getType() != Base::Light) {
        return Unsupported;
    }
    if (!base->featuresLoaded()) {
        return FeaturesUnknown;
    }
    return base->hasFeature(LightFeatures::Color) ? Supported : Unsupported;
}

QVariantMap ColorWheel::state(QObject* entity) {
    auto light = qobject_cast<Light*>(entity);

    QVariantMap result;
    result.insert(QStringLiteral("on"), light && light->getState() == LightStates::On);
    result.insert(QStringLiteral("known"), light && light->isColorKnown());
    // the colour is kept in HSV, an achromatic one has the hue -1
    result.insert(QStringLiteral("hue"), light ? qMax(0, light->getColor().hsvHue()) : 0);
    result.insert(QStringLiteral("saturation"), light ? light->getColor().hsvSaturation() : 0);
    return result;
}

QVariantMap ColorWheel::pick(qreal dx, qreal dy, qreal radius) {
    const qreal distance = qSqrt(dx * dx + dy * dy);

    int hue = 0;
    if (distance > 0) {
        // the screen's y axis points down
        const qreal angle = qRadiansToDegrees(qAtan2(-dy, dx)) - 90.0;
        hue = qRound(angle);
        hue = ((hue % HUE_MAX) + HUE_MAX) % HUE_MAX;
    }

    const qreal fraction = radius > 0 ? qMin(1.0, distance / radius) : 0.0;

    QVariantMap result;
    result.insert(QStringLiteral("hue"), hue);
    result.insert(QStringLiteral("saturation"), qRound(fraction * SATURATION_MAX));
    return result;
}

QPointF ColorWheel::position(int hue, int saturation, qreal radius) {
    const qreal angle = qDegreesToRadians(angleOf(hue));
    const qreal distance = qBound(0, saturation, SATURATION_MAX) * radius / SATURATION_MAX;
    return QPointF(distance * qCos(angle), -distance * qSin(angle));
}

QColor ColorWheel::color(int hue, int saturation) {
    return QColor::fromHsv(((hue % HUE_MAX) + HUE_MAX) % HUE_MAX, qBound(0, saturation, SATURATION_MAX), 255);
}

QVariantMap ColorWheel::command(int hue, int saturation) {
    QVariantMap params;
    params.insert(QStringLiteral("hue"), qBound(0, hue, HUE_MAX));
    params.insert(QStringLiteral("saturation"), qBound(0, saturation, SATURATION_MAX));

    QVariantMap result;
    result.insert(QStringLiteral("command"), QStringLiteral("light.on"));
    result.insert(QStringLiteral("params"), params);
    return result;
}

ColorWheelDisc::ColorWheelDisc(QQuickItem* parent) : QQuickPaintedItem(parent) {
    setAntialiasing(true);
}

void ColorWheelDisc::paint(QPainter* painter) {
    const qreal   diameter = qMin(width(), height());
    const QPointF center(width() / 2, height() / 2);
    const QRectF  disc(center.x() - diameter / 2, center.y() - diameter / 2, diameter, diameter);

    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);

    // The hues around the centre. The RGB values of a hue are linear between multiples of 60 degrees, so these
    // stops give the exact colors.
    QConicalGradient hues(center, angleOf(0));
    for (int hue = 0; hue < HUE_MAX; hue += 60) {
        hues.setColorAt(static_cast<qreal>(hue) / HUE_MAX, QColor::fromHsv(hue, SATURATION_MAX, 255));
    }
    hues.setColorAt(1, QColor::fromHsv(0, SATURATION_MAX, 255));
    painter->setBrush(hues);
    painter->drawEllipse(disc);

    // White over the hues, fading to the rim: saturation grows linearly with the distance from the centre
    QRadialGradient saturation(center, diameter / 2);
    saturation.setColorAt(0, QColor(255, 255, 255, 255));
    saturation.setColorAt(1, QColor(255, 255, 255, 0));
    painter->setBrush(saturation);
    painter->drawEllipse(disc);
}

void ColorWheelDisc::geometryChanged(const QRectF& newGeometry, const QRectF& oldGeometry) {
    QQuickPaintedItem::geometryChanged(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size()) {
        update();
    }
}

}  // namespace entity
}  // namespace ui
}  // namespace uc

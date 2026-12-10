// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "toggleFeature.h"

#include "climate.h"
#include "entity.h"
#include "light.h"
#include "mediaPlayer.h"
#include "remote.h"
#include "switch.h"

namespace uc {
namespace ui {
namespace entity {

namespace {

const QString ON_OFF = QStringLiteral("on_off");
const QString MUTE = QStringLiteral("mute");
const QString SHUFFLE = QStringLiteral("shuffle");

// Supported if the entity has the features the toggle needs, as far as its features are loaded
int requirement(Base* base, bool met) {
    if (base->featuresLoaded()) {
        return met ? ToggleFeature::Supported : ToggleFeature::Unsupported;
    }
    return ToggleFeature::FeaturesUnknown;
}

QVariantMap toCommand(Base* base, const QString& command, const QVariantMap& params = QVariantMap()) {
    QVariantMap result;
    result.insert(QStringLiteral("command"), base->getTypeAsString() + QStringLiteral(".") + command);
    result.insert(QStringLiteral("params"), params);
    return result;
}

QVariantMap onOffCommand(Base* base, bool hasToggle, bool shownOn) {
    if (hasToggle) {
        return toCommand(base, QStringLiteral("toggle"));
    }
    return toCommand(base, shownOn ? QStringLiteral("off") : QStringLiteral("on"));
}

}  // namespace

ToggleFeature::ToggleFeature(QObject* parent) : QObject(parent) {}

QString ToggleFeature::resolve(const QString& feature) {
    if (feature.isEmpty() || feature == QStringLiteral("default")) {
        return ON_OFF;
    }
    return feature;
}

int ToggleFeature::support(QObject* entity, const QString& feature) {
    auto base = qobject_cast<Base*>(entity);
    if (!base) {
        return Unsupported;
    }

    const QString resolved = resolve(feature);

    switch (base->getType()) {
        case Base::Switch:
        case Base::Light:
            // on_off is always present
            return resolved == ON_OFF ? Supported : Unsupported;
        case Base::Media_player:
            if (resolved == ON_OFF) {
                return requirement(base, base->hasFeature(MediaPlayerFeatures::On_off));
            }
            if (resolved == MUTE) {
                return requirement(base, base->hasFeature(MediaPlayerFeatures::Mute_toggle) ||
                                             (base->hasFeature(MediaPlayerFeatures::Mute) &&
                                              base->hasFeature(MediaPlayerFeatures::Unmute)));
            }
            if (resolved == SHUFFLE) {
                return requirement(base, base->hasFeature(MediaPlayerFeatures::Shuffle));
            }
            return Unsupported;
        case Base::Climate:
            if (resolved == ON_OFF) {
                return requirement(base, base->hasFeature(ClimateFeatures::On_off));
            }
            return Unsupported;
        case Base::Remote:
            // with toggle alone the state of the remote is unknown
            if (resolved == ON_OFF) {
                return requirement(base, base->hasFeature(RemoteFeatures::On_off));
            }
            return Unsupported;
        default:
            return Unsupported;
    }
}

bool ToggleFeature::isOn(QObject* entity, const QString& feature) {
    auto base = qobject_cast<Base*>(entity);
    if (!base || support(entity, feature) == Unsupported) {
        return false;
    }

    const QString resolved = resolve(feature);
    const int     state = base->getState();

    switch (base->getType()) {
        case Base::Switch:
            return state == SwitchStates::On;
        case Base::Light:
            return state == LightStates::On;
        case Base::Media_player: {
            auto player = qobject_cast<MediaPlayer*>(entity);
            if (resolved == MUTE) {
                return player && player->getMuted();
            }
            if (resolved == SHUFFLE) {
                return player && player->getShuffle();
            }
            switch (state) {
                case MediaPlayerStates::On:
                case MediaPlayerStates::Playing:
                case MediaPlayerStates::Paused:
                case MediaPlayerStates::Buffering:
                case MediaPlayerStates::Standby:
                    return true;
                default:
                    return false;
            }
        }
        case Base::Climate:
            return state != ClimateStates::Off && state != ClimateStates::Unknown &&
                   state != ClimateStates::Unavailable;
        case Base::Remote:
            return state == RemoteStates::On;
        default:
            return false;
    }
}

QVariantMap ToggleFeature::command(QObject* entity, const QString& feature, bool shownOn) {
    auto base = qobject_cast<Base*>(entity);
    if (!base || support(entity, feature) == Unsupported) {
        return QVariantMap();
    }

    const QString resolved = resolve(feature);

    switch (base->getType()) {
        case Base::Switch:
            return onOffCommand(base, base->hasFeature(SwitchFeatures::Toggle), shownOn);
        case Base::Light:
            return onOffCommand(base, base->hasFeature(LightFeatures::Toggle), shownOn);
        case Base::Media_player:
            if (resolved == MUTE) {
                if (base->hasFeature(MediaPlayerFeatures::Mute_toggle)) {
                    return toCommand(base, QStringLiteral("mute_toggle"));
                }
                return toCommand(base, shownOn ? QStringLiteral("unmute") : QStringLiteral("mute"));
            }
            if (resolved == SHUFFLE) {
                return toCommand(base, QStringLiteral("shuffle"), {{QStringLiteral("shuffle"), !shownOn}});
            }
            return onOffCommand(base, base->hasFeature(MediaPlayerFeatures::Toggle), shownOn);
        case Base::Climate:
            return onOffCommand(base, false, shownOn);
        case Base::Remote:
            return onOffCommand(base, base->hasFeature(RemoteFeatures::Toggle), shownOn);
        default:
            return QVariantMap();
    }
}

bool ToggleFeature::reportsState(QObject* entity) {
    auto toggleSwitch = qobject_cast<Switch*>(entity);
    return !toggleSwitch || toggleSwitch->isReadable();
}

}  // namespace entity
}  // namespace ui
}  // namespace uc

// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

/**
 * @see https://github.com/unfoldedcircle/core-api/blob/main/doc/entities/entity_sensor.md
 */

#include <QLocale>
#include <QTimeZone>

#include "entity.h"

namespace uc {
namespace ui {
namespace entity {

class SensorAttributes : public QObject {
    Q_GADGET
 public:
    enum Enum { State, Value, Unit };
    Q_ENUM(Enum)

    /**
     * @brief Convert a string to SensorAttributes:Enum
     * @param key string representation of the enum
     * @param ok out parameter for conversion flag
     * @return the converted enum type. Attention: the ok flag MUST be checked, the enum might be invalid.
     */
    static Enum fromString(const QString& key, bool *ok) {
        return static_cast<Enum>(QMetaEnum::fromType<Enum>().keyToValue(uc::Util::FirstToUpper(key).toUtf8(), ok));
    }
};

class SensorStates : public QObject {
    Q_OBJECT
 public:
    enum Enum { Unavailable = 0, Unknown, On };
    Q_ENUM(Enum)

    static QString getTranslatedString(Enum state) {
        switch (state) {
            case Enum::Unavailable:
                return QCoreApplication::translate("Sensor state", "Unavailable");
            case Enum::Unknown:
                return QCoreApplication::translate("Sensor state", "Unknown");
            case Enum::On:
                //: Device state: switched on. Not the preposition "on".
                return QCoreApplication::translate("Sensor state", "On");
            default:
                return Util::convertEnumToString<Enum>(state);
        }
    }
};

class SensorCommands : public QObject {
    Q_GADGET
 public:
    enum Enum {};
    Q_ENUM(Enum)
};

class SensorDeviceClass : public QObject {
    Q_GADGET
 public:
    // Supported sensor device classes.
    // WARNING: changing device classes requires QML screen support! The screen is registered in entityScreens.cpp
    enum Enum {
        Custom,
        Battery,
        Current,
        Energy,
        Humidity,
        Power,
        Temperature,
        Voltage,
        Binary,
        Date,
        Duration,
        Timestamp
    };
    Q_ENUM(Enum)

    /**
     * @brief Convert a string to SensorDeviceClass:Enum
     * @param key string representation of the enum
     * @return the converted enum type, or Enum::Custom if no match
     */
    static Enum fromString(const QString& key) {
        bool ok;
        Enum res = static_cast<Enum>(QMetaEnum::fromType<Enum>().keyToValue(uc::Util::FirstToUpper(key).toUtf8(), &ok));
        if (ok) {
            return res;
        }
        return Enum::Custom;
    }

    static QString toString(Enum value) { return QVariant::fromValue(value).toString(); }
};

class BinarySensorDeviceClass : public QObject {
    Q_GADGET
 public:
    enum Enum {
        None,
        Battery,
        Battery_charging,
        Carbon_monoxide,
        Cold,
        Connectivity,
        Door,
        Garage_door,
        Gas,
        Heat,
        Light,
        Lock,
        Moisture,
        Motion,
        Moving,
        Occupancy,
        Opening,
        Plug,
        Power,
        Presence,
        Problem,
        Running,
        Safety,
        Smoke,
        Sound,
        Tamper,
        Update,
        Vibration,
        Window
    };
    Q_ENUM(Enum)

    /**
     * @brief Convert a string to BinarySensorDeviceClass:Enum
     * @param key string representation of the enum in lower_comel_case notation.
     * @return the converted enum type, or Enum::None if no match
     */
    static Enum fromString(const QString& key) {
        bool ok;
        Enum res = static_cast<Enum>(QMetaEnum::fromType<Enum>().keyToValue(uc::Util::FirstToUpper(key).toUtf8(), &ok));
        if (ok) {
            return res;
        }
        return Enum::None;
    }

    static QString toString(Enum value) { return QVariant::fromValue(value).toString(); }

    static QString getTranslatedValue(Enum deviceClass, const QString &value) {
        if (value.toLower() == "on") {
            switch (deviceClass) {
                case Enum::Battery:
                    //: Battery sensor state: battery is normal.
                    return QCoreApplication::translate("Binary sensor state battery", "Normal");
                case Enum::Battery_charging:
                    return QCoreApplication::translate("Binary sensor state battery_charging", "Charging");
                case Enum::Cold:
                    //: Temperature sensor state: too cold.
                    return QCoreApplication::translate("Binary sensor state cold", "Cold");
                case Enum::Connectivity:
                    return QCoreApplication::translate("Binary sensor state connectivity", "Connected");
                case Enum::Door:
                case Enum::Garage_door:
                    //: Door sensor state: the door is open. An adjective, not the action.
                    return QCoreApplication::translate("Binary sensor state door", "Opened");
                case Enum::Carbon_monoxide:
                case Enum::Gas:
                    //: Sensor state: the sensor has detected something. Pairs with "Clear".
                    return QCoreApplication::translate("Binary sensor state gas", "Detected");
                case Enum::Heat:
                    //: Temperature sensor state: too hot. Not "popular" or "trending".
                    return QCoreApplication::translate("Binary sensor state heat", "Hot");
                case Enum::Light:
                    return QCoreApplication::translate("Binary sensor state light", "Light detected");
                case Enum::Lock:
                    //: Lock sensor state: the lock is unlocked.
                    return QCoreApplication::translate("Binary sensor state lock", "Unlocked");
                case Enum::Moisture:
                    return QCoreApplication::translate("Binary sensor state moisture", "Wet");
                case Enum::Motion:
                    //: Sensor state: the sensor has detected something. Pairs with "Clear".
                    return QCoreApplication::translate("Binary sensor state motion", "Detected");
                case Enum::Moving:
                    //: Sensor state: the object is in motion. Not "relocating" or "moving house".
                    return QCoreApplication::translate("Binary sensor state moving", "Moving");
                case Enum::Occupancy:
                    //: Sensor state: the sensor has detected something. Pairs with "Clear".
                    return QCoreApplication::translate("Binary sensor state occupancy", "Detected");
                case Enum::Opening:
                    //: State: the cover, window or door is open. An adjective, not the action "to open".
                    return QCoreApplication::translate("Binary sensor state opening", "Open");
                case Enum::Plug:
                    //: Plug sensor state: connected to mains power.
                    return QCoreApplication::translate("Binary sensor state plug", "Plugged in");
                case Enum::Power:
                    //: Device state: switched on. Not the preposition "on".
                    return QCoreApplication::translate("Binary sensor state power", "On");
                case Enum::Presence:
                    //: Presence sensor state: the person is at home. Not the Home screen or a home page.
                    return QCoreApplication::translate("Binary sensor state presence", "Home");
                case Enum::Problem:
                    return QCoreApplication::translate("Binary sensor state problem", "Problem");
                case Enum::Running:
                    //: Sensor state: the machine is in operation. Not the sport.
                    return QCoreApplication::translate("Binary sensor state running", "Running");
                case Enum::Safety:
                    //: Safety sensor state: a hazard is present.
                    return QCoreApplication::translate("Binary sensor state safety", "Unsafe");
                case Enum::Smoke:
                    //: Sensor state: the sensor has detected something. Pairs with "Clear".
                    return QCoreApplication::translate("Binary sensor state smoke", "Detected");
                case Enum::Sound:
                    //: Sensor state: the sensor has detected something. Pairs with "Clear".
                    return QCoreApplication::translate("Binary sensor state sound", "Detected");
                case Enum::Tamper:
                    return QCoreApplication::translate("Binary sensor state tamper", "Tampering detected");
                case Enum::Update:
                    return QCoreApplication::translate("Binary sensor state update", "Update detected");
                case Enum::Vibration:
                    //: Sensor state: the sensor has detected something. Pairs with "Clear".
                    return QCoreApplication::translate("Binary sensor state vibration", "Detected");
                case Enum::Window:
                    //: State: the cover, window or door is open. An adjective, not the action "to open".
                    return QCoreApplication::translate("Binary sensor state window", "Open");
                default:
                    //: Device state: switched on. Not the preposition "on".
                    return QCoreApplication::translate("Binary sensor state without device class", "On");
            }
        } else {
            switch (deviceClass) {
                case Enum::Battery:
                    //: Battery sensor state: battery is low.
                    return QCoreApplication::translate("Binary sensor state battery", "Low");
                case Enum::Battery_charging:
                    return QCoreApplication::translate("Binary sensor state battery_charging", "Not charging");
                case Enum::Cold:
                    //: Temperature sensor state: normal temperature.
                    return QCoreApplication::translate("Binary sensor state cold", "Normal");
                case Enum::Connectivity:
                    return QCoreApplication::translate("Binary sensor state connectivity", "Disconnected");
                case Enum::Door:
                case Enum::Garage_door:
                    //: Door sensor state: the door is closed.
                    return QCoreApplication::translate("Binary sensor state door", "Closed");
                case Enum::Carbon_monoxide:
                case Enum::Gas:
                    //: Gas sensor state: no gas detected. Not the verb "to clear".
                    return QCoreApplication::translate("Binary sensor state gas", "Clear");
                case Enum::Heat:
                    //: Temperature sensor state: normal temperature.
                    return QCoreApplication::translate("Binary sensor state heat", "Normal");
                case Enum::Light:
                    return QCoreApplication::translate("Binary sensor state light", "No light");
                case Enum::Lock:
                    //: Lock sensor state: the lock is locked.
                    return QCoreApplication::translate("Binary sensor state lock", "Locked");
                case Enum::Moisture:
                    return QCoreApplication::translate("Binary sensor state moisture", "Dry");
                case Enum::Motion:
                    //: Motion sensor state: no motion detected. Not the verb "to clear".
                    return QCoreApplication::translate("Binary sensor state motion", "Clear");
                case Enum::Moving:
                    //: Sensor state: the object is stationary.
                    return QCoreApplication::translate("Binary sensor state moving", "Not moving");
                case Enum::Occupancy:
                    //: Occupancy sensor state: the room is unoccupied. Not the verb "to clear".
                    return QCoreApplication::translate("Binary sensor state occupancy", "Clear");
                case Enum::Opening:
                    //: State: the cover, window or door is closed.
                    return QCoreApplication::translate("Binary sensor state opening", "Closed");
                case Enum::Plug:
                    //: Plug sensor state: disconnected from mains power.
                    return QCoreApplication::translate("Binary sensor state plug", "Unplugged");
                case Enum::Power:
                    //: Device state: switched off.
                    return QCoreApplication::translate("Binary sensor state power", "Off");
                case Enum::Presence:
                    //: Presence sensor state: the person is away.
                    return QCoreApplication::translate("Binary sensor state presence", "Not home");
                case Enum::Problem:
                    return QCoreApplication::translate("Binary sensor state problem", "Ok");
                case Enum::Running:
                    //: Sensor state: the machine is not in operation.
                    return QCoreApplication::translate("Binary sensor state running", "Not running");
                case Enum::Safety:
                    //: Safety sensor state: no hazard.
                    return QCoreApplication::translate("Binary sensor state safety", "Safe");
                case Enum::Smoke:
                    //: Smoke sensor state: no smoke detected. Not the verb "to clear".
                    return QCoreApplication::translate("Binary sensor state smoke", "Clear");
                case Enum::Sound:
                    //: Sound sensor state: no sound detected. Not the verb "to clear".
                    return QCoreApplication::translate("Binary sensor state sound", "Clear");
                case Enum::Tamper:
                    //: Tamper sensor state: no tampering detected. Not the verb "to clear".
                    return QCoreApplication::translate("Binary sensor state tamper", "Clear");
                case Enum::Update:
                    return QCoreApplication::translate("Binary sensor state update", "Up-to-date");
                case Enum::Vibration:
                    //: Vibration sensor state: no vibration detected. Not the verb "to clear".
                    return QCoreApplication::translate("Binary sensor state vibration", "Clear");
                case Enum::Window:
                    //: State: the cover, window or door is closed.
                    return QCoreApplication::translate("Binary sensor state window", "Closed");
                default:
                    //: Device state: switched off.
                    return QCoreApplication::translate("Binary sensor state without device class", "Off");
            }
        }
    }
};

class Sensor : public Base {
    Q_OBJECT

    Q_PROPERTY(QString value READ getValue NOTIFY valueChanged)
    Q_PROPERTY(QString unit READ getUnit NOTIFY unitChanged)

    // options
    Q_PROPERTY(QString customLabel READ getCustomLabel NOTIFY optionsChanged)
    Q_PROPERTY(QString customUnit READ getCustomUnit NOTIFY optionsChanged)
    Q_PROPERTY(QString nativeUnit READ getNativeUnit NOTIFY optionsChanged)
    // effective number of decimal places of a numeric value, -1 for the automatic format
    Q_PROPERTY(int decimals READ getDecimals NOTIFY valueChanged)
    Q_PROPERTY(int minValue READ getMinValue NOTIFY optionsChanged)
    Q_PROPERTY(int maxValue READ getMaxValue NOTIFY optionsChanged)

 public:
    explicit Sensor(const QString &id, QVariantMap nameI18n, const QString &language, const QString &icon,
                    const QString &area, const QString &deviceClass, bool enabled, QVariantMap attributes,
                    QVariantMap options, const QString &integrationId, QObject *parent);
    ~Sensor();

    // The value as it is shown. A binary sensor's on/off is translated here, with the binary device class that is
    // current, so a language change and a later unit (device class) change are reflected. A numeric value is
    // formatted with the effective decimals, a text value is shown as reported. A timestamp, a date and a duration
    // in d, h or min are formatted as date, time or time span; a value that is not in their format is shown as any
    // other value.
    QString getValue();
    // The unit to show after the value: the reported unit, else the custom_unit option, else the default unit of the
    // device class. Empty for a duration that is shown as a time span, which names its units.
    QString getUnit() { return timeSpan().isEmpty() ? sensorUnit() : QString(); }

    // options
    QString getCustomLabel() { return m_customLabel; }
    QString getCustomUnit() { return m_customUnit; }
    QString getNativeUnit() { return m_nativeUnit; }
    int     getDecimals() { return m_userDecimals >= 0 ? m_userDecimals : m_decimals; }
    int     getMinValue() { return m_minValue; }
    int     getMaxValue() { return m_maxValue; }

    bool updateAttribute(const QString &attribute, QVariant data) override;
    bool updateOptions(QVariant data) override;

    QString getStateInfo() override {
        if (m_sensorDeviceClass == SensorDeviceClass::Binary) {
            return getValue();
        } else {
            return getValue() + " " + getUnit();
        }
    }

    void onLanguageChangedTypeSpecific() override;

 public slots:
    // Language, time zone and 12 / 24 hour format of the Remote: the format of a timestamp and a date.
    void onDateTimeFormatChanged(const QString& language, const QString& timezone, bool clock24h);

 signals:
    void valueChanged();
    void unitChanged();
    void optionsChanged();

 private:
    // The duration as time span, empty if the sensor is not a duration or the value is not shown as a time span.
    QString timeSpan() const;
    // The unit the value is measured in.
    QString sensorUnit() const;

    QVariant m_value;
    // reported with the value, empty if not reported
    QString m_unit;
    // of the device class
    QString m_defaultUnit;

    // format of a timestamp and a date
    QLocale   m_locale;
    QTimeZone m_timeZone;
    bool      m_clock24h = true;

    SensorDeviceClass::Enum       m_sensorDeviceClass;
    BinarySensorDeviceClass::Enum m_binarySensorDeviceClass;

    // options
    void applyOptions(const QVariantMap& options);

    QString m_customLabel;
    QString m_customUnit;
    QString m_nativeUnit;
    // decimals option of the driver and the user override in options.user, -1 if not set
    int     m_decimals;
    int     m_userDecimals = -1;
    int     m_minValue = 0;
    int     m_maxValue = 0;
};

}  // namespace entity
}  // namespace ui
}  // namespace uc

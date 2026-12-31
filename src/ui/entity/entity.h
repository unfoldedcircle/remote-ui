// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QVariant>
#include <QCoreApplication>
#include <QTimer>

#include "../../logging.h"
#include "../../util.h"

namespace uc {
namespace ui {
namespace entity {

class Base : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString id READ getId CONSTANT)
    Q_PROPERTY(QString name READ getName NOTIFY nameChanged)
    Q_PROPERTY(QString icon READ getIcon NOTIFY iconChanged)
    Q_PROPERTY(QString area READ getArea NOTIFY areaChanged)
    Q_PROPERTY(int state READ getState NOTIFY stateChanged)
    Q_PROPERTY(QString stateAsString READ getStateAsString NOTIFY stateAsStringChanged)
    Q_PROPERTY(QString stateInfo READ getStateInfo NOTIFY stateInfoChanged)
    Q_PROPERTY(Type type READ getType CONSTANT)
    Q_PROPERTY(bool enabled READ isEnabled NOTIFY entityEnabledChanged)
    Q_PROPERTY(QString integrationId READ getIntegration CONSTANT)
    Q_PROPERTY(bool commandInProgress READ getCommandInProgress NOTIFY commandInProgressChanged)
    // The features can change at any time, for example with the content a media player plays. A QML binding reads this
    // property to follow them: hasFeature() and the like are functions, a binding that calls one is not updated.
    Q_PROPERTY(QVariantList features READ getFeatures NOTIFY featuresChanged)

 public:
    enum Type {
        Unsupported,
        Button,
        Switch,
        Climate,
        Cover,
        Light,
        Media_player,
        Remote,
        Sensor,
        Activity,
        Macro,
        Voice_assistant,
        Select,
        Number,
        Webview,
        Video_stream
    };
    Q_ENUM(Type)

    enum CommonAttributes { Name, Icon, Area };
    Q_ENUM(CommonAttributes)

    explicit Base(const QString &id, QVariantMap nameI18n, const QString &language, const QString &icon,
                  const QString &area, Type type, bool enabled, QVariantMap attributes,
                  const QString &integration = QString(), bool selected = false, QObject *parent = nullptr);
    ~Base();

    // Q_PROPERTY METHODS
    QString             getId() { return m_id; }
    QString             getName() { return m_name; }
    QVariantMap         getNameI18n() { return m_name_i18n; }
    QString             getIcon() { return m_icon; }
    QString             getArea() { return m_area; }
    int                 getState() { return m_state; }
    QString             getStateAsString() { return m_stateAsString; }
    virtual QString     getStateInfo() { return m_stateInfo; }
    Type                getType() { return m_type; }
    Q_INVOKABLE QString getTypeAsString() { return Util::convertEnumToString<Type>(m_type).toLower(); }
    Q_INVOKABLE QString getDeviceClass() { return m_deviceClass; }
    bool                isEnabled() { return m_enabled; }
    bool                getCommandInProgress() { return m_commandInProgress; }
    QVariantList        getFeatures() const { return QVariantList(m_features.cbegin(), m_features.cend()); }

    void setCommandInProgress(bool value) {
        if (m_commandInProgress == value) {
            return;
        }
        m_commandInProgress = value;
        emit commandInProgressChanged();
    }

    Q_INVOKABLE bool hasFeature(int feature);
    Q_INVOKABLE bool hasAllFeatures(QVariantList features);
    Q_INVOKABLE bool hasAnyFeature(QVariantList features);
    // Whether the feature list has been populated. Configured entities are
    // bulk-loaded without their features (only get_entity delivers them), so
    // this is false until the entity has been fetched individually.
    Q_INVOKABLE bool featuresLoaded() { return !m_features.isEmpty(); }

    virtual Q_INVOKABLE void turnOn() {}
    virtual Q_INVOKABLE void turnOff() {}

    bool setFriendlyName(QVariantMap nameI18n, const QString &language);
    bool setIcon(const QString &icon);
    bool setArea(const QString &area);
    bool setState(int state);

    void sendCommand(const QString &cmd, QVariantMap params);
    void sendCommand(const QString &cmd);

    template <class T>
    bool updateFeatures(const QStringList &features) {
        m_features.clear();
        bool allValid = true;

        for (const QString &feature : features) {
            bool ok = false;
            const int featureValue = Util::convertStringToEnum<T>(uc::Util::FirstToUpper(feature), &ok);

            if (!ok) {
                qCWarning(lcEntity()) << "Ignoring unsupported feature" << feature << "for entity" << m_id;
                allValid = false;
                continue;
            }

            m_features.append(featureValue);
        }

        emit featuresChanged();

        return allValid;
    }

    virtual bool updateAttribute(const QString &attribute, QVariant data) {
        Q_UNUSED(attribute)
        Q_UNUSED(data)
        return false;
    }

    virtual bool updateOptions(QVariant data) {
        Q_UNUSED(data)
        return false;
    }

    /**
     * @brief All attributes of one change from the core have been applied with updateAttribute(), the state last.
     * For attributes that only make sense together, such as a media position and its timestamp.
     */
    virtual void attributesApplied() {}

    /**
     * @brief A command of this entity has been answered: executed, or failed for good, after the last attempt.
     * A command that was never sent, such as a duplicate of a command still being executed, is not reported.
     * @param command the command as sent, with the entity type prefix, e.g. `number.set_value`
     */
    virtual void commandFinished(const QString& command, const QVariantMap& params, bool success) {
        Q_UNUSED(command)
        Q_UNUSED(params)
        Q_UNUSED(success)
    }

    QString getIntegration() { return m_integration; }
    QString getSorting() { return m_name.toLower() + m_integration.toLower() + m_id.toLower() + m_area.toLower(); }
    bool    getSelected() { return m_selected; }
    void    setSelected(bool selected) { m_selected = selected; }

    virtual void onLanguageChangedTypeSpecific() {}

 public:
    /**
     * @return true if the entity type has a power state that can be corrected with the core's set_entity_state
     * operation ("fix state"). Mirrors the core's supported type list: sensors, buttons, selects, covers, voice
     * assistants and macros have no on/off state.
     */
    static bool supportsPowerStateFix(Type type) {
        switch (type) {
            case Switch:
            case Light:
            case Climate:
            case Media_player:
            case Remote:
            case Activity:
                return true;
            default:
                return false;
        }
    }

    static Type typeFromString(const QString &key, bool *ok = nullptr) {
        return Util::convertStringToEnum<Type>(key, ok);
    }

 signals:
    void nameChanged();
    void iconChanged();
    void areaChanged();
    void stateChanged(QString entityId, int newState);
    void stateAsStringChanged();
    void stateInfoChanged();
    void entityEnabledChanged();
    void integrationIdChanged();
    void commandInProgressChanged();
    void featuresChanged();
    // A command of this entity has been answered, see commandFinished(). For QML, which cannot override it.
    void commandResult(QString command, bool success);

    void command(QString entityId, QString command, QVariantMap parmas);

    void uiOpened();
    void uiClosed();

 public slots:
    void onLanguageChanged(QString language);
    void onStateChanged(QString entityId, int newState);

 protected:
    QString     m_id;
    QString     m_name;
    QVariantMap m_name_i18n;
    QString     m_icon;
    QString     m_area;
    int         m_state;
    QString     m_stateAsString;
    QString     m_stateInfo;
    Type        m_type;
    QString     m_deviceClass;
    bool        m_enabled;
    bool        m_commandInProgress = false;

    QList<int> m_features;

    QString m_integration;
    bool    m_selected;
};

}  // namespace entity
}  // namespace ui
}  // namespace uc

// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "entity.h"
#include "sequenceStep.h"

namespace uc {
namespace ui {
namespace entity {

class ActivityFeatures : public QObject {
    Q_GADGET
 public:
    // Core-API ActivityFeature: on_off when the activity has an off sequence, otherwise only start; the core
    // sends stop as well
    enum Enum { On_off, Start, Stop };
    Q_ENUM(Enum)
};

class ActivityAttributes : public QObject {
    Q_GADGET
 public:
    enum Enum { State, Step, Timeout, Total_steps };
    Q_ENUM(Enum)
};

class ActivityStates : public QObject {
    Q_OBJECT
 public:
    enum Enum { Unavailable = 0, Unknown, On, Off, Running, Error, Completed, Timeout };
    Q_ENUM(Enum)

    static QString getTranslatedString(Enum state) {
        switch (state) {
            case Enum::Unavailable:
                return QCoreApplication::translate("Activity state", "Unavailable");
            case Enum::Unknown:
                return QCoreApplication::translate("Activity state", "Unknown");
            case Enum::On:
                //: Device state: switched on. Not the preposition "on".
                return QCoreApplication::translate("Activity state", "On");
            case Enum::Off:
                //: Device state: switched off.
                return QCoreApplication::translate("Activity state", "Off");
            case Enum::Running:
                //: Activity state: the activity is executing.
                return QCoreApplication::translate("Activity state", "Running");
            case Enum::Error:
                return QCoreApplication::translate("Activity state", "Error");
            case Enum::Completed:
                return QCoreApplication::translate("Activity state", "Completed");
            case Enum::Timeout:
                return QCoreApplication::translate("Activity state", "Timeout");
            default:
                return Util::convertEnumToString<Enum>(state);
        }
    }
};

class ActivityCommands : public QObject {
    Q_GADGET
 public:
    enum Enum { On, Off };
    Q_ENUM(Enum)
};

class ActivityDeviceClass : public QObject {
    Q_GADGET
 public:
    enum Enum { Activity };
    Q_ENUM(Enum)
};

class ActivitySliderConfig : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool enabled READ getEnabled NOTIFY enabledChanged)
    Q_PROPERTY(QString entityId READ getEntityId NOTIFY entityIdChanged)
    Q_PROPERTY(QString entityFeature READ getEntityFeature NOTIFY entityFeatureChanged)

 public:
    ActivitySliderConfig() {}
    ~ActivitySliderConfig() {}

    bool getEnabled() { return m_enabled; }
    QString getEntityId() { return m_entityId; }
    QString getEntityFeature() { return m_entityFeature; }

    void setEnabled(bool value);
    void setEntityId(const QString& entityId);
    void setEntityFeature(const QString& entityFeature);

 signals:
    void enabledChanged();
    void entityIdChanged();
    void entityFeatureChanged();

 private:
    // an activity without a touch_slider option has the slider enabled with the default slider feature (Core-API)
    bool    m_enabled = true;
    QString m_entityId = "default";
    QString m_entityFeature = "default";
};

class Activity : public Base {
    Q_OBJECT

    Q_PROPERTY(int totalSteps READ getTotalSteps NOTIFY totalStepsChanged)
    Q_PROPERTY(SequenceStep *currentStep READ getCurrentStep NOTIFY currentStepChanged)
    Q_PROPERTY(int timeout READ getTimeout NOTIFY timeoutChanged)

    // options
    Q_PROPERTY(QVariantList buttonMapping READ getButtonMapping NOTIFY buttonMappingChanged)
    Q_PROPERTY(QVariantMap ui READ getUiConfig NOTIFY uiConfigChanged)
    Q_PROPERTY(QStringList includedEntities READ getIncludedEntities NOTIFY includedEntitiesChanged)
    // included entities whose power state can be corrected ("fix states"), see Base::supportsPowerStateFix()
    Q_PROPERTY(QStringList fixableEntities READ getFixableEntities NOTIFY includedEntitiesChanged)
    Q_PROPERTY(QStringList onSequenceEntities READ getOnSequenceEntities NOTIFY onSequenceEntitiesChanged)
    Q_PROPERTY(QStringList offSequenceEntities READ getOffSequenceEntities NOTIFY offSequenceEntitiesChanged)

    Q_PROPERTY(QString voiceAssistantEntityId READ getVoiceAssistantEntityId NOTIFY voiceAssistantEntityIdChanged)
    Q_PROPERTY(QString voiceAssistantProfileId READ getVoiceAssistantProfileId NOTIFY voiceAssistantProfileIdChanged)

    Q_PROPERTY(QObject* sliderConfig READ getSliderConfig NOTIFY sliderConfigChanged)

    Q_PROPERTY(bool readyCheck READ getReadyCheck NOTIFY readyCheckChanged)

 public:
    explicit Activity(const QString &id, QVariantMap nameI18n, const QString &language, const QString &icon,
                      const QString &area, const QString &deviceClass, const QStringList &features, bool enabled,
                      QVariantMap attributes, QVariantMap options, const QString &integrationId, QObject *parent);
    ~Activity();

    int           getTotalSteps() { return m_totalSteps; }
    SequenceStep *getCurrentStep() { return &m_currentStep; }
    int           getTimeout() { return m_timeout; }

    // options
    QVariantList getButtonMapping() { return m_buttonMapping; }
    QVariantMap  getUiConfig() { return m_uiConfig; }

    QString getVoiceAssistantEntityId() { return m_voiceAssistantEntityId; }
    QString getVoiceAssistantProfileId() { return m_voiceAssistantProfileId; }

    QStringList  getIncludedEntities();
    QStringList  getFixableEntities();
    QStringList  getOnSequenceEntities() { return m_onSequenceEntities; }
    QStringList  getOffSequenceEntities() { return m_offSequenceEntities; }

    Q_INVOKABLE void turnOn() override;
    Q_INVOKABLE void turnOff() override;

    // commands needed by activity bar
    Q_INVOKABLE void playPause();
    Q_INVOKABLE void volumeUp();
    Q_INVOKABLE void volumeDown();
    Q_INVOKABLE void muteToggle();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void next();

    Q_INVOKABLE void clearCurrentStep();

    void sendCommand(ActivityCommands::Enum cmd, QVariantMap params);
    void sendCommand(ActivityCommands::Enum cmd);
    bool updateAttribute(const QString &attribute, QVariant data) override;
    bool updateOptions(QVariant data) override;

    void onLanguageChangedTypeSpecific() override;

    QObject* getSliderConfig() { return &m_sliderConfig; }

    bool getReadyCheck() { return m_readyCheck; }

    /**
     * @brief Marks the activity as started from this remote, so that the next transition to the On
     *        state is not reported as an external start via startedExternally().
     */
    void markStartedFromRemote() { m_startedFromRemote = true; }

 signals:
    void totalStepsChanged();
    void currentStepChanged();
    void timeoutChanged();
    void buttonMappingChanged();
    void uiConfigChanged();
    void includedEntitiesChanged();
    void onSequenceEntitiesChanged();
    void offSequenceEntitiesChanged();
    void sliderConfigChanged();
    void readyCheckChanged();
    void voiceAssistantEntityIdChanged();
    void voiceAssistantProfileIdChanged();
    void addToActivities(QString entityId);
    void removeFromActivities(QString entityId);
    // cmdId is the command the run was started with ("activity.on" or "activity.off"), so that a failed run can
    // be repeated in the same direction
    void startedRunning(QString entityId, QString cmdId);
    // the activity turned on without being started from this remote, e.g. through the API
    void startedExternally(QString entityId);
    void sendCommandToEntity(QString entityId, QString command, QVariantMap params = QVariantMap());

 private:
    int          m_totalSteps = 0;
    SequenceStep m_currentStep;
    int          m_timeout = 0;

    // options
    QVariantList m_buttonMapping;
    QVariantMap  m_uiConfig;
    QVariantList m_includedEntities;
    QStringList  m_onSequenceEntities;
    QStringList  m_offSequenceEntities;

    QString m_voiceAssistantEntityId;
    QString m_voiceAssistantProfileId;

    ActivitySliderConfig m_sliderConfig;

    bool m_readyCheck = true;

    // set when a start command was sent from this remote, cleared when the activity settles again
    bool m_startedFromRemote = false;
    // the last state the core reported that says whether the activity is running: not Unavailable or Unknown,
    // and not the Unavailable every entity is set to while the core is disconnected
    int m_lastReportedState = -1;

    // set while a sequence started from this remote has not reported its outcome yet
    bool m_sequencePending = false;

    void updateSliderConfig(QVariantMap data);
    void updateVoiceAssistantConfig(QVariantMap data);
    void updateSequences(QVariantMap data);
    void updateReadyCheck(bool value);

    void sendButtonMappingCommand(const QString &buttonName, bool shortPress = true);
};

}  // namespace entity
}  // namespace ui
}  // namespace uc

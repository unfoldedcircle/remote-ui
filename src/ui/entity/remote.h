// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "holdableEntity.h"

namespace uc {
namespace ui {
namespace entity {

class RemoteFeatures : public QObject {
    Q_GADGET
 public:
    // Core-API RemoteFeature: send and on_off. The core's own remotes send "send", the remotes of integration
    // drivers "send_cmd" (the name the entity document uses), and both send toggle.
    enum Enum { Send, Send_cmd, On_off, Toggle, Press_and_hold };
    Q_ENUM(Enum)
};

class RemoteAttributes : public QObject {
    Q_GADGET
 public:
    enum Enum { State };
    Q_ENUM(Enum)
};

class RemoteStates : public QObject {
    Q_OBJECT
 public:
    enum Enum { Unavailable = 0, Unknown, On, Off };
    Q_ENUM(Enum)

    static QString getTranslatedString(Enum state) {
        switch (state) {
            case Enum::Unavailable:
                return QCoreApplication::translate("Remote state", "Unavailable");
            case Enum::Unknown:
                return QCoreApplication::translate("Remote state", "Unknown");
            case Enum::On:
                //: Device state: switched on. Not the preposition "on".
                return QCoreApplication::translate("Remote state", "On");
            case Enum::Off:
                //: Device state: switched off.
                return QCoreApplication::translate("Remote state", "Off");
            default:
                return Util::convertEnumToString<Enum>(state);
        }
    }
};

class RemoteCommands : public QObject {
    Q_GADGET
 public:
    enum Enum { On, Off };
    Q_ENUM(Enum)
};

class RemoteDeviceClass : public QObject {
    Q_GADGET
 public:
    enum Enum { Remote };
    Q_ENUM(Enum)
};

class Remote : public HoldableEntity {
    Q_OBJECT

    // options
    Q_PROPERTY(QVariantList buttonMapping READ getButtonMapping NOTIFY buttonMappingChanged)
    Q_PROPERTY(QVariantMap ui READ getUiConfig NOTIFY uiConfigChanged)

 public:
    explicit Remote(const QString &id, QVariantMap nameI18n, const QString &language, const QString &icon,
                    const QString &area, const QString &deviceClass, const QStringList &features, bool enabled,
                    QVariantMap attributes, QVariantMap options, const QString &integrationId, QObject *parent);
    ~Remote();

    // options
    QVariantList getButtonMapping() { return m_buttonMapping; }
    QVariantMap  getUiConfig() { return m_uiConfig; }

    Q_INVOKABLE void turnOn() override;
    Q_INVOKABLE void turnOff() override;
    Q_INVOKABLE void toggle();

    /**
     * @brief The tap of a page button on the remote's own screen: a simple command is sent with the command the
     * remote takes (simpleSendCommand()), any other command as configured.
     */
    Q_INVOKABLE void pageButtonTapped(const QString &cmdId, const QVariantMap &params);

    /**
     * @return true for a remote the core provides for an IR codeset, false for a Bluetooth remote and the remotes of
     * integration drivers
     */
    bool isIrRemote() const;

    // `repeat` of the command sent for every auto-repeat of a held simple command: keeps the dock's continuous IR
    // repeat going between the auto-repeats
    static constexpr int kHoldRepeatCount = 4;

    void sendCommand(RemoteCommands::Enum cmd, QVariantMap params);
    void sendCommand(RemoteCommands::Enum cmd);
    bool updateAttribute(const QString &attribute, QVariant data) override;
    bool updateOptions(QVariant data) override;

    void onLanguageChangedTypeSpecific() override;

 signals:
    void buttonMappingChanged();
    void uiConfigChanged();

 protected:
    // a simple command, or the `command` of a `remote.send` or `remote.send_cmd` that has no other params
    QString holdCommand(const QString &cmdId, const QVariantMap &params) const override;
    // a remote with the feature `press_and_hold`, and an IR remote, which doesn't announce it
    bool takesHold() override { return hasFeature(RemoteFeatures::Press_and_hold) || isIrRemote(); }
    // an IR remote gets an entity command, such as a sequence, at the press, and again while a repeating button is held
    PressForm pressForm(const QString &button, const QString &cmdId, const QVariantMap &params) override;
    // a Bluetooth remote names its commands by the Bluetooth key codes
    bool      isSinglePressCommand(const QString &command) const override;
    Command   heldRepeat(const QString &command) override;
    QString   stopCommand() const override { return QStringLiteral("remote.stop_send"); }

 private:
    static bool isSimpleCommand(const QString &cmdId);
    // the `command` of a `remote.send` or `remote.send_cmd` that has no other params, or an empty string
    static QString singleCommand(const QString &cmdId, const QVariantMap &params);
    // the command that sends a simple command to this remote: `remote.send` for a remote with the feature `send`,
    // `remote.send_cmd` for every other. The core doesn't execute the other one for its IR remotes.
    QString simpleSendCommand();

    // options
    QVariantList m_buttonMapping;
    QVariantMap  m_uiConfig;
};

}  // namespace entity
}  // namespace ui
}  // namespace uc

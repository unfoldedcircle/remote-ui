// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "remote.h"

#include <QRegularExpression>
#include <QSet>

#include "../../logging.h"
#include "../../util.h"
#include "../repeatingButtons.h"

namespace uc {
namespace ui {
namespace entity {

Remote::Remote(const QString &id, QVariantMap nameI18n, const QString &language, const QString &icon,
               const QString &area, const QString &deviceClass, const QStringList &features, bool enabled,
               QVariantMap attributes, QVariantMap options, const QString &integrationId, QObject *parent)
    : HoldableEntity(id, nameI18n, language, icon, area, Type::Remote, enabled, attributes, integrationId, parent) {
    qCDebug(lcRemote()) << "Remote entity constructor";

    updateFeatures<RemoteFeatures::Enum>(features);

    // attributes
    if (attributes.size() > 0) {
        for (QVariantMap::iterator i = attributes.begin(); i != attributes.end(); i++) {
            updateAttribute(uc::Util::FirstToUpper(i.key()), i.value());
        }
    }

    // device class
    int deviceClassEnum = -1;

    if (!deviceClass.isEmpty()) {
        deviceClassEnum = Util::convertStringToEnum<RemoteDeviceClass::Enum>(deviceClass);
    }

    if (deviceClassEnum != -1) {
        m_deviceClass = deviceClass;
    } else {
        m_deviceClass = QVariant::fromValue(RemoteDeviceClass::Remote).toString();
    }

    // options
    if (options.contains("user_interface")) {
        m_uiConfig = options.value("user_interface").toMap();
    }

    if (options.contains("button_mapping")) {
        m_buttonMapping = options.value("button_mapping").toList();
    }
}

Remote::~Remote() { qCDebug(lcRemote()) << "Remote entity destructor"; }

void Remote::turnOn() { sendCommand(RemoteCommands::On); }

void Remote::turnOff() { sendCommand(RemoteCommands::Off); }

void Remote::toggle() {
    if (m_state == RemoteStates::On) {
        turnOff();
    } else {
        turnOn();
    }
}

void Remote::pageButtonTapped(const QString &cmdId, const QVariantMap &params) {
    if (isSimpleCommand(cmdId)) {
        emit command(m_id, simpleSendCommand(), QVariantMap{{QStringLiteral("command"), cmdId}});
    } else {
        emit command(m_id, cmdId, params);
    }
}

bool Remote::isIrRemote() const {
    // the core's own integration for IR remotes; Bluetooth remotes are uc_bt.main
    return m_integration == QLatin1String("uc.main");
}

bool Remote::isSimpleCommand(const QString &cmdId) {
    return !cmdId.contains(QLatin1String("remote."));
}

QString Remote::singleCommand(const QString &cmdId, const QVariantMap &params) {
    if ((cmdId.compare(QLatin1String("remote.send"), Qt::CaseInsensitive) == 0 ||
         cmdId.compare(QLatin1String("remote.send_cmd"), Qt::CaseInsensitive) == 0) &&
        params.size() == 1 && params.contains(QStringLiteral("command"))) {
        return params.value(QStringLiteral("command")).toString();
    }
    return QString();
}

QString Remote::holdCommand(const QString &cmdId, const QVariantMap &params) const {
    const QString command = isSimpleCommand(cmdId) ? cmdId : singleCommand(cmdId, params);
    return command.trimmed().isEmpty() ? QString() : command;
}

HoldableEntity::PressForm Remote::pressForm(const QString &button, const QString &cmdId, const QVariantMap &params) {
    if (isIrRemote() && !isSimpleCommand(cmdId) && !isPowerCommand(cmdId, params)) {
        return PressForm{false, isRepeatingButton(button)};
    }
    return HoldableEntity::pressForm(button, cmdId, params);
}

bool Remote::isSinglePressCommand(const QString &command) const {
    static const QRegularExpression kBluetoothKey(QStringLiteral("^(KEY|KEYPAD|CONSUMER|SYSTEM)_"));
    // every other key is sent once: there are too many to list them
    static const QSet<QString> kRepeatingKeys{QStringLiteral("CONSUMER_VOLUME_INCREMENT"),
                                              QStringLiteral("CONSUMER_VOLUME_DECREMENT"),
                                              QStringLiteral("KEY_VOLUME_UP"),
                                              QStringLiteral("KEY_VOLUME_DOWN"),
                                              QStringLiteral("KEY_MEDIA_VOLUME_UP"),
                                              QStringLiteral("KEY_MEDIA_VOLUME_DOWN"),
                                              QStringLiteral("KEY_UP_ARROW"),
                                              QStringLiteral("KEY_DOWN_ARROW"),
                                              QStringLiteral("KEY_LEFT_ARROW"),
                                              QStringLiteral("KEY_RIGHT_ARROW"),
                                              QStringLiteral("CONSUMER_MENU_UP"),
                                              QStringLiteral("CONSUMER_MENU_DOWN"),
                                              QStringLiteral("CONSUMER_MENU_LEFT"),
                                              QStringLiteral("CONSUMER_MENU_RIGHT"),
                                              QStringLiteral("CONSUMER_CHANNEL_INCREMENT"),
                                              QStringLiteral("CONSUMER_CHANNEL_DECREMENT"),
                                              QStringLiteral("KEY_PAGE_UP"),
                                              QStringLiteral("KEY_PAGE_DOWN"),
                                              QStringLiteral("CONSUMER_FAST_FORWARD"),
                                              QStringLiteral("CONSUMER_REWIND"),
                                              QStringLiteral("KEY_BACKSPACE")};

    // integrations use some of these prefixes for names of their own, e.g. KEY_VOLUP
    if (m_integration == QLatin1String("uc_bt.main") && kBluetoothKey.match(command).hasMatch()) {
        return !kRepeatingKeys.contains(command);
    }
    return HoldableEntity::isSinglePressCommand(command);
}

HoldableEntity::Command Remote::heldRepeat(const QString &command) {
    return Command{simpleSendCommand(), QVariantMap{{QStringLiteral("command"), command},
                                                    {QStringLiteral("repeat"), kHoldRepeatCount},
                                                    {QStringLiteral("press"), true}}};
}

QString Remote::simpleSendCommand() {
    // the bulk entity load has no features: until they are fetched, an IR remote is known by its integration
    const bool takesSend = featuresLoaded() ? hasFeature(RemoteFeatures::Send) : isIrRemote();
    return takesSend ? QStringLiteral("remote.send") : QStringLiteral("remote.send_cmd");
}

void Remote::sendCommand(RemoteCommands::Enum cmd, QVariantMap params) {
    Base::sendCommand(QVariant::fromValue(cmd).toString(), params);
}

void Remote::sendCommand(RemoteCommands::Enum cmd) { sendCommand(cmd, QVariantMap()); }

bool Remote::updateAttribute(const QString &attribute, QVariant data) {
    bool ok = false;

    // convert to enum
    RemoteAttributes::Enum attributeEnum = Util::convertStringToEnum<RemoteAttributes::Enum>(attribute);

    switch (attributeEnum) {
        case RemoteAttributes::State: {
            int newState = Util::convertStringToEnum<RemoteStates::Enum>(uc::Util::FirstToUpper(data.toString()));
            if (m_state != newState && newState != -1) {
                m_state = newState;
                ok      = true;
                emit stateChanged(m_id, m_state);

                m_stateAsString = RemoteStates::getTranslatedString(static_cast<RemoteStates::Enum>(m_state));
                emit stateAsStringChanged();

                m_stateInfo = getStateAsString();
                emit stateInfoChanged();
            }
            break;
        }
    }

    return ok;
}

bool Remote::updateOptions(QVariant data) {
    bool        ok      = false;
    QVariantMap options = data.toMap();

    if (options.contains("user_interface")) {
        m_uiConfig = options.value("user_interface").toMap();
        ok         = true;
        emit uiConfigChanged();
    }

    if (options.contains("button_mapping")) {
        m_buttonMapping = options.value("button_mapping").toList();
        ok              = true;
        emit buttonMappingChanged();
    }

    return ok;
}

void Remote::onLanguageChangedTypeSpecific()
{
    QTimer::singleShot(500, this, [=]() {
        m_stateAsString = RemoteStates::getTranslatedString(static_cast<RemoteStates::Enum>(m_state));
        emit stateAsStringChanged();

        m_stateInfo = getStateAsString();
        emit stateInfoChanged();
    });
}

}  // namespace entity
}  // namespace ui
}  // namespace uc

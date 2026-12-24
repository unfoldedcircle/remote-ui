// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QKeyEvent>
#include <QMutex>
#include <QPointer>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QTimer>
#include <QVector>

#include "../core/enums.h"
#include "../hardware/hardwareModel.h"
#include "repeatingButtons.h"

namespace uc {
namespace ui {

class InputController : public QQuickItem {
    Q_OBJECT

    Q_PROPERTY(QObject* activeItem READ activeItem NOTIFY activeItemChanged)
    // True from the first physical key press until the screen is touched again. Pages use it to
    // show their keypad selection only while the keypad is actually in use: a screen opened by
    // touch shows no selection, and touching resets it.
    Q_PROPERTY(bool keypadActive READ keypadActive NOTIFY keypadActiveChanged)

 public:
    explicit InputController(hw::HardwareModel::Enum model);
    ~InputController();

    enum Buttons {
        BACK = Qt::Key::Key_Exit,
        HOME = Qt::Key::Key_Home,
        VOICE = Qt::Key::Key_F3,
        VOLUME_UP = Qt::Key::Key_VolumeUp,
        VOLUME_DOWN = Qt::Key::Key_VolumeDown,
        GREEN = Qt::Key::Key_Green,
        DPAD_UP = Qt::Key::Key_Up,
        YELLOW = Qt::Key::Key_Yellow,
        DPAD_LEFT = Qt::Key::Key_Left,
        DPAD_MIDDLE = Qt::Key::Key_Return,
        DPAD_RIGHT = Qt::Key::Key_Right,
        RED = Qt::Key::Key_Red,
        DPAD_DOWN = Qt::Key::Key_Down,
        BLUE = Qt::Key::Key_Blue,
        CHANNEL_UP = Qt::Key::Key_ChannelUp,
        CHANNEL_DOWN = Qt::Key::Key_ChannelDown,
        MUTE = Qt::Key::Key_VolumeMute,
        PREV = Qt::Key::Key_AudioRewind,
        PLAY = Qt::Key::Key_MediaTogglePlayPause,
        NEXT = Qt::Key::Key_AudioForward,
        POWER = Qt::Key::Key_PowerOff,
        STOP = Qt::Key::Key_Stop,
        RECORD = Qt::Key::Key_MediaRecord,
        MENU = Qt::Key::Key_F4
    };
    Q_ENUM(Buttons)

    QObject* activeItem() const { return m_activeItem.data(); }
    bool     keypadActive() const { return m_keypadActive; }
    // True only while the handlers of the key press run that made the keypad active, the first press after a touch
    // or after the start. A list that keeps a current row while the keypad is not active shows that row on this
    // press instead of moving past it.
    Q_INVOKABLE bool pressActivatedKeypad() const { return m_pressActivatedKeypad; }

    /// true if a held button repeats a command on every auto-repeat, see repeatingButtons.h
    Q_INVOKABLE bool isRepeatingButton(const QString& button) const { return uc::ui::isRepeatingButton(button); }

    Q_INVOKABLE void setSource(QObject* source);
    Q_INVOKABLE void emitKey(Qt::Key key, bool release = false);
    // Button simulator: a held key auto-repeats like a held device key until it is released.
    Q_INVOKABLE void pressSimulatorKey(Qt::Key key);
    Q_INVOKABLE void releaseSimulatorKey(Qt::Key key);
    Q_INVOKABLE void blockInput(bool value);

    Q_INVOKABLE void setBaseOwner(QObject* obj);

    Q_INVOKABLE void takeControl(QObject* item);
    Q_INVOKABLE void releaseControl(QObject* item = nullptr);

    static QObject* qmlInstance(QQmlEngine* engine, QJSEngine* scriptEngine);

 signals:
    void globalPowerLongPressed();
    void keyPressed(QString key);
    void keyPressedFor(QObject* owner, QString key);
    void keyReleased(QString key);
    void keyReleasedFor(QObject* owner, QString key);
    void activeItemChanged();
    void keypadActiveChanged();
    // touch input is discarded from now on, its releases included (low power, suspend, blocked input): a touch that
    // is still held never ends
    void touchInputBlocked();

 public slots:
    void onPowerModeChanged(core::PowerEnums::PowerMode powerMode);

 protected:
    bool eventFilter(QObject* obj, QEvent* event) override;

 private slots:
    void onOwnerDestroyed(QObject* owner);

 private:
    static InputController* s_instance;

    void sendKeyEvent(QEvent::Type type, Qt::Key key, bool autoRepeat);
    void cleanupStack();
    bool updateActive();
    void notifyActiveChanged(bool changed);
    void emitKeyRelease(int key, const QString& mappedKey);
    void cancelDeferredRelease(int key);
    void setKeypadActive(bool active);

    QMutex m_mutex;

    hw::HardwareModel::Enum m_model;

    QPointer<QObject> m_source;

    QPointer<QObject>             m_activeItem;
    QPointer<QObject>             m_baseOwner;
    QVector<QPointer<QObject>>    m_stack;
    QHash<int, QPointer<QObject>> m_keyOwner;
    QHash<int, QTimer*>           m_deferredRelease;

    bool m_blockInput = false;
    bool m_keypadActive = false;
    bool m_pressActivatedKeypad = false;
    bool m_blockTouchInput = false;

    QHash<int, QString> m_keyCodeMapping{
        {Qt::Key::Key_Exit, "BACK"},
        {Qt::Key::Key_Home, "HOME"},
        {Qt::Key::Key_F3, "VOICE"},
        {Qt::Key::Key_VolumeUp, "VOLUME_UP"},
        {Qt::Key::Key_VolumeDown, "VOLUME_DOWN"},
        {Qt::Key::Key_Green, "GREEN"},
        {Qt::Key::Key_Up, "DPAD_UP"},
        {Qt::Key::Key_Yellow, "YELLOW"},
        {Qt::Key::Key_Left, "DPAD_LEFT"},
        {Qt::Key::Key_Return, "DPAD_MIDDLE"},
        {Qt::Key::Key_Right, "DPAD_RIGHT"},
        {Qt::Key::Key_Red, "RED"},
        {Qt::Key::Key_Down, "DPAD_DOWN"},
        {Qt::Key::Key_Blue, "BLUE"},
        {Qt::Key::Key_ChannelUp, "CHANNEL_UP"},
        {Qt::Key::Key_ChannelDown, "CHANNEL_DOWN"},
        {Qt::Key::Key_VolumeMute, "MUTE"},
        {Qt::Key::Key_AudioRewind, "PREV"},
        {Qt::Key::Key_MediaTogglePlayPause, "PLAY"},
        {Qt::Key::Key_AudioForward, "NEXT"},
        {Qt::Key::Key_PowerOff, "POWER"},
        {Qt::Key::Key_Stop, "STOP"},
        {Qt::Key::Key_MediaRecord, "RECORD"},
        {Qt::Key::Key_F4, "MENU"},
    };

    QTimer m_globalPowerHoldTimer;
    bool   m_globalPowerPressed = false;
    bool   m_globalPowerLongPressTriggered = false;

    QTimer  m_simulatorRepeatTimer;
    Qt::Key m_simulatorKey = Qt::Key_unknown;
};

}  // namespace ui
}  // namespace uc

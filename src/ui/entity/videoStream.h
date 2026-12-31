// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

/**
 * @see https://github.com/unfoldedcircle/core-api/blob/main/doc/entities/entity_video_stream.md
 */

#include "../../video/videosource.h"
#include "entity.h"

namespace uc {
namespace ui {
namespace entity {

// the commands of a video stream, without the "video_stream." prefix the core removes in its entity_command request
class VideoStreamCommands : public QObject {
    Q_GADGET
 public:
    enum Enum { Open, Close };
    Q_ENUM(Enum)
};

class VideoStreamDeviceClass : public QObject {
    Q_GADGET
 public:
    enum Enum { Video_stream };
    Q_ENUM(Enum)
};

/**
 * Video stream entity: the picture of a camera, which the UI shows fullscreen or in a widget of an activity page. As
 * for a web view, the UI executes its commands (WebViewController), and its secrets only reach the UI's session: they
 * live in the VideoSource values, which QML hands to the VideoStream item without being able to read them. Its states
 * are WebviewStates.
 */
class VideoStream : public Base {
    Q_OBJECT

    // the options with the address: false when the integration delivers the address at every connection
    // (WebViewController::requestVideoSource())
    Q_PROPERTY(bool hasSource READ hasSource NOTIFY optionsChanged)
    Q_PROPERTY(uc::video::VideoSource source READ getSource NOTIFY sourceChanged)
    // the still picture shown while the stream connects
    Q_PROPERTY(bool hasStill READ hasStill NOTIFY optionsChanged)
    Q_PROPERTY(uc::video::VideoSource still READ getStill NOTIFY sourceChanged)
    // the options below are the effective ones: the user override, else the option
    // "contain" or "cover"
    Q_PROPERTY(QString fit READ getFit NOTIFY optionsChanged)
    Q_PROPERTY(bool landscape READ getLandscape NOTIFY optionsChanged)
    // seconds, 0: only the display timeout of the remote applies
    Q_PROPERTY(int keepAwake READ getKeepAwake NOTIFY optionsChanged)

 public:
    explicit VideoStream(const QString &id, QVariantMap nameI18n, const QString &language, const QString &icon,
                         const QString &area, bool enabled, QVariantMap attributes, QVariantMap options,
                         const QString &integrationId, QObject *parent);

    bool               hasSource() const { return !m_source.url.isEmpty(); }
    video::VideoSource getSource() const { return m_source; }
    bool               hasStill() const { return !m_still.url.isEmpty(); }
    video::VideoSource getStill() const { return m_still; }
    QString            getFit() const { return m_fit; }
    bool               getLandscape() const { return m_landscape; }
    int                getKeepAwake() const { return m_keepAwake; }

    bool    updateAttribute(const QString &attribute, QVariant data) override;
    bool    updateOptions(QVariant data) override;
    QString getStateInfo() override;
    void    onLanguageChangedTypeSpecific() override;

    // the address, type, login and certificate exception of the entity options, or of the integration's answer
    static video::VideoSource sourceOf(const QVariantMap &options);

 signals:
    void optionsChanged();
    void sourceChanged();

 private:
    video::VideoSource m_source;
    video::VideoSource m_still;
    QString            m_fit;
    bool               m_landscape = false;
    int                m_keepAwake = 0;
};

}  // namespace entity
}  // namespace ui
}  // namespace uc

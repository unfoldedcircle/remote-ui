// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "videoStream.h"

#include <QUrl>

#include "../../logging.h"
#include "../../util.h"
#include "webview.h"

namespace uc {
namespace ui {
namespace entity {

VideoStream::VideoStream(const QString &id, QVariantMap nameI18n, const QString &language, const QString &icon,
                         const QString &area, bool enabled, QVariantMap attributes, QVariantMap options,
                         const QString &integrationId, QObject *parent)
    : Base(id, nameI18n, language, icon, area, Type::Video_stream, enabled, attributes, integrationId, false, parent) {
    // no device classes: one screen for every video stream
    m_deviceClass = QVariant::fromValue(VideoStreamDeviceClass::Video_stream).toString();

    updateOptions(options);
    updateAttribute(QStringLiteral("State"), attributes.value("state"));
}

bool VideoStream::updateAttribute(const QString &attribute, QVariant data) {
    const int newState = Util::convertStringToEnum<WebviewStates::Enum>(Util::FirstToUpper(data.toString()));
    if (attribute != QLatin1String("State") || newState == -1 || newState == m_state) {
        return false;
    }
    m_state = newState;
    emit stateChanged(m_id, m_state);
    m_stateAsString = WebviewStates::getTranslatedString(static_cast<WebviewStates::Enum>(m_state));
    emit stateAsStringChanged();
    emit stateInfoChanged();
    return true;
}

QString VideoStream::getStateInfo() {
    // the tile shows the state only when the stream cannot be shown, like a web view
    return m_state == WebviewStates::On ? QString() : m_stateAsString;
}

void VideoStream::onLanguageChangedTypeSpecific() {
    QTimer::singleShot(500, this, [this] {
        m_stateAsString = WebviewStates::getTranslatedString(static_cast<WebviewStates::Enum>(m_state));
        emit stateAsStringChanged();
        emit stateInfoChanged();
    });
}

video::VideoSource VideoStream::sourceOf(const QVariantMap &options) {
    video::VideoSource source;
    source.url = options.value("url").toString();

    const QString type = options.value("type").toString();
    if (source.url.startsWith(QLatin1String("rtsp"), Qt::CaseInsensitive)) {
        source.type = UC_VIDEO_TYPE_RTSP;
    } else if (type == QLatin1String("hls")) {
        source.type = UC_VIDEO_TYPE_HLS;
    } else if (type == QLatin1String("mjpeg")) {
        source.type = UC_VIDEO_TYPE_MJPEG;
    } else if (type == QLatin1String("snapshot")) {
        source.type = UC_VIDEO_TYPE_SNAPSHOT;
    }
    source.stillInterval = options.value("snapshot_interval").toInt();
    source.access.setAccess(options);
    return source;
}

bool VideoStream::updateOptions(QVariant data) {
    // the core delivers the complete options: a missing option has its default value
    const QVariantMap options = data.toMap();
    const QVariantMap user = options.value("user").toMap();
    const auto        effective = [&](const QString &name, const QVariant &defaultValue) {
        const QVariant value = user.value(name);
        return value.isNull() ? options.value(name, defaultValue) : value;
    };
    m_fit = effective("fit", "contain").toString();
    m_landscape = effective("landscape", false).toBool();
    m_keepAwake = qBound(0, effective("keep_awake", 120).toInt(), 3600);

    const video::VideoSource source = sourceOf(options);
    video::VideoSource       still;
    still.url = options.value("snapshot_url").toString();
    still.type = UC_VIDEO_TYPE_SNAPSHOT;
    still.stillInterval = source.stillInterval;
    // the login and the certificate exception are for the host of the stream, on any port, or without its address (on
    // demand) for the host of the still picture
    if (source.url.isEmpty() || QUrl(still.url).host() == QUrl(source.url).host()) {
        still.access = source.access;
    }

    const bool changed = !(source == m_source) || !(still == m_still);
    m_source = source;
    m_still = still;
    emit optionsChanged();
    if (changed) {
        emit sourceChanged();
    }
    return true;
}

}  // namespace entity
}  // namespace ui
}  // namespace uc

// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "videoitem.h"

#include <QLibrary>
#include <QQuickWindow>
#include <type_traits>

#include "../logging.h"
#include "../webview/webviewlibrary.h"
#include "../webview/webviewtexture.h"

namespace uc {
namespace video {

namespace {

VideoFunctions loadLibrary() {
    VideoFunctions f;
    QLibrary       library(QStringLiteral("ucvideo"), 1);
    if (!library.load()) {
        qCInfo(lcVideo()) << "Video unavailable:" << library.errorString();
        return f;
    }
    const auto resolve = [&library](auto* function, const char* symbol) {
        *function = reinterpret_cast<std::remove_pointer_t<decltype(function)>>(library.resolve(symbol));
    };
    resolve(&f.api_version, "uc_video_api_version");
    resolve(&f.library_version, "uc_video_library_version");
    resolve(&f.create, "uc_video_new");
    resolve(&f.open, "uc_video_open");
    resolve(&f.close, "uc_video_close");
    resolve(&f.destroy, "uc_video_free");
    resolve(&f.acquire_frame, "uc_video_acquire_frame");
    resolve(&f.release_frame, "uc_video_release_frame");
    if (f.api_version && f.library_version) {
        qCInfo(lcVideo()) << "Loaded libucvideo" << f.library_version() << "API" << f.api_version()
                          << "(needed:" << UC_VIDEO_API_VERSION << ")";
    }
    return f;
}

VideoFunctions& lib() {
    static VideoFunctions functions = loadLibrary();
    return functions;
}

QRectF centred(const QSizeF& size, const QSizeF& area) {
    return QRectF(QPointF((area.width() - size.width()) / 2, (area.height() - size.height()) / 2), size);
}

}  // namespace

VideoItem::VideoItem() : m_available(isLibraryAvailable()) {
    setFlag(ItemHasContents);
}

VideoItem::~VideoItem() {
    if (m_player) {
        lib().destroy(m_player);
    }
    releaseFrames(m_frames.drain());
}

void VideoItem::registerQmlTypes() {
    qmlRegisterType<VideoItem>("UC.Video", 1, 0, "VideoStream");
    qRegisterMetaType<VideoSource>();
}

bool VideoItem::isLibraryAvailable() {
    return lib().api_version && lib().api_version() == UC_VIDEO_API_VERSION;
}

void VideoItem::setFunctionsForTest(const VideoFunctions& functions) {
    lib() = functions;
}

void VideoItem::setSource(const VideoSource& source) {
    if (source == m_source) {
        return;
    }
    stop();
    m_source = source;
    emit sourceChanged();
    updatePlayback();
}

void VideoItem::setPlaying(bool playing) {
    if (playing == m_playing) {
        return;
    }
    m_playing = playing;
    emit playingChanged();
    updatePlayback();
}

void VideoItem::setFillMode(FillMode fillMode) {
    if (fillMode == m_fillMode) {
        return;
    }
    m_fillMode = fillMode;
    emit fillModeChanged();
    update();
}

// ---- playback ----------------------------------------------------------------------------------------------------

void VideoItem::updatePlayback() {
    const bool play =
        m_available && m_playing && !m_source.url.isEmpty() && isVisible() && window() && window()->isVisible();
    if (play && m_session == 0) {
        open();
    } else if (!play) {
        stop();
    }
}

void VideoItem::open() {
    if (!m_player) {
        uc_video_callbacks callbacks{};
        callbacks.struct_size = sizeof callbacks;
        callbacks.state = &VideoItem::onStateCb;
        callbacks.frame = &VideoItem::onFrameCb;
        m_player = lib().create(webview::WebViewLibrary::eglDisplay(), &callbacks, this);
    }

    using Auth = webview::WebViewSite::Auth;
    const webview::WebViewSite& access = m_source.access;
    const QByteArray            url = m_source.url.toUtf8();
    const QByteArray            user = access.authUser().toUtf8();
    const QByteArray            secret = access.authSecret().toUtf8();
    const QByteArray            headerName = access.authHeaderName().toUtf8();
    const QByteArray            sha256 = access.tlsCertificateSha256().toLatin1();

    uc_video_source source{};
    source.struct_size = sizeof source;
    source.type = m_source.type;
    source.url = url.constData();
    source.still_interval = m_source.stillInterval;
    switch (access.auth()) {
        case Auth::None:
            break;
        case Auth::Basic:
            source.auth = UC_VIDEO_AUTH_BASIC;
            source.username = user.constData();
            source.password = secret.constData();
            break;
        case Auth::Bearer:
            source.auth = UC_VIDEO_AUTH_BEARER;
            source.token = secret.constData();
            break;
        case Auth::Header:
            source.auth = UC_VIDEO_AUTH_HEADER;
            source.header_name = headerName.constData();
            source.header_value = secret.constData();
            break;
        case Auth::Url:
            source.auth = UC_VIDEO_AUTH_URL;
            source.token = secret.constData();
            break;
    }
    source.allow_invalid_certificate = access.tlsAllowInvalidCertificate() ? 1 : 0;
    source.certificate_sha256 = sha256.isEmpty() ? nullptr : sha256.constData();
    m_session = static_cast<uint32_t>(lib().open(m_player, &source));
}

void VideoItem::stop() {
    if (m_session == 0) {
        return;
    }
    lib().close(m_player);
    m_session = 0;
    releaseFrames(m_frames.drain());
    update();
    setSourceSize(QSize(0, 0));
    setPlaybackState(UC_VIDEO_STATE_STOPPED, UC_VIDEO_REASON_NONE);
}

// No callback runs once uc_video_free() has returned, and Qt drops the events of a deleted item.
void VideoItem::onStateCb(uc_video*, uint32_t session, int state, int reason, void* user) {
    auto*      item = static_cast<VideoItem*>(user);
    const auto handler = [=] {
        if (session == item->m_session) {
            item->setPlaybackState(state, reason);
        }
    };
    QMetaObject::invokeMethod(item, handler, Qt::QueuedConnection);
}

void VideoItem::onFrameCb(uc_video*, uint32_t session, void* user) {
    auto*      item = static_cast<VideoItem*>(user);
    const auto handler = [=] {
        if (session == item->m_session) {
            item->takeFrame();
        }
    };
    QMetaObject::invokeMethod(item, handler, Qt::QueuedConnection);
}

void VideoItem::setPlaybackState(int state, int reason) {
    if (state < Stopped || state > Error) {
        return;
    }
    m_playbackState = static_cast<PlaybackState>(state);
    m_reason = reason < ReasonNone || reason > ReasonInternal ? ReasonInternal : static_cast<Reason>(reason);
    qCDebug(lcVideo()) << m_playbackState << m_reason;
    emit playbackStateChanged();
}

void VideoItem::setSourceSize(const QSize& size) {
    if (size != m_sourceSize) {
        m_sourceSize = size;
        emit sourceSizeChanged();
    }
}

// ---- pictures ----------------------------------------------------------------------------------------------------

void VideoItem::takeFrame() {
    const uc_video_frame* picture = lib().acquire_frame(m_player);
    if (!picture) {
        return;
    }
    uc_webview_frame frame{};
    frame.egl_image = picture->egl_image;
    frame.width = picture->width;
    frame.height = picture->height;
    frame.handle = const_cast<uc_video_frame*>(picture);
    frame.pixels = picture->pixels;
    frame.stride = picture->stride;
    if (void* replaced = m_frames.push(frame)) {
        releaseFrames({replaced});
    }
    setSourceSize(QSize(frame.width, frame.height));
    update();
}

void VideoItem::releaseFrames(const QVector<void*>& frames) {
    for (void* frame : frames) {
        lib().release_frame(static_cast<const uc_video_frame*>(frame));
    }
}

QSGNode* VideoItem::updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData*) {
    // render thread, GUI thread blocked
    auto*      node = static_cast<webview::WebViewNode*>(oldNode);
    const bool swapped = m_frames.swap();
    if (!m_frames.hasCurrent()) {
        delete node;
        return nullptr;
    }
    const uc_webview_frame& frame = m_frames.current();
    if (swapped || !node) {
        if (!node) {
            node = new webview::WebViewNode();
        }
        if (!node->setFrame(window(), frame, QImage::Format_RGBA8888)) {
            delete node;
            return nullptr;
        }
    }
    const QSizeF picture(frame.width, frame.height);
    if (m_fillMode == Contain) {
        node->setRect(centred(picture.scaled(size(), Qt::KeepAspectRatio), size()));
        node->setSourceRect(QRectF(QPointF(), picture));
    } else {
        node->setRect(boundingRect());
        node->setSourceRect(centred(size().scaled(picture, Qt::KeepAspectRatio), picture));
    }
    return node;
}

void VideoItem::itemChange(ItemChange change, const ItemChangeData& value) {
    QQuickItem::itemChange(change, value);
    if (change == ItemSceneChange) {
        disconnect(m_frameSwappedConnection);
        disconnect(m_windowVisibleConnection);
        if (value.window) {
            // emitted on the render thread: a new picture is on the screen, the one before it can go
            m_frameSwappedConnection = connect(
                value.window, &QQuickWindow::frameSwapped, this,
                [this] { releaseFrames(m_frames.takeReport().released); }, Qt::QueuedConnection);
            // the display-off path hides the window (src/system/power.h)
            m_windowVisibleConnection =
                connect(value.window, &QWindow::visibleChanged, this, [this] { updatePlayback(); });
        }
        updatePlayback();
    } else if (change == ItemVisibleHasChanged) {
        updatePlayback();
    }
}

void VideoItem::releaseResources() {
    // GUI thread, before the scene graph goes or the item changes its window
    releaseFrames(m_frames.drain());
    QQuickItem::releaseResources();
}

}  // namespace video
}  // namespace uc

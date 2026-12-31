// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QQuickItem>
#include <QSize>

#include "../webview/webviewframequeue.h"
#include "uc_video.h"
#include "videosource.h"

namespace uc {
namespace video {

// The functions of libucvideo.so.1, all null without the library.
struct VideoFunctions {
    decltype(&uc_video_api_version)     api_version = nullptr;
    decltype(&uc_video_library_version) library_version = nullptr;
    decltype(&uc_video_new)             create = nullptr;
    decltype(&uc_video_open)            open = nullptr;
    decltype(&uc_video_close)           close = nullptr;
    decltype(&uc_video_free)            destroy = nullptr;
    decltype(&uc_video_acquire_frame)   acquire_frame = nullptr;
    decltype(&uc_video_release_frame)   release_frame = nullptr;
};

/**
 * QML `VideoStream` (module UC.Video 1.0): shows the pictures of the firmware's libucvideo.so.1, which is loaded with
 * the first item. Without the library, or with another API version, `available` is false and the item stays empty.
 *
 * The item plays while `playing` is set and it is visible in a visible window; otherwise it has no connection and no
 * picture. After the state Error, set `playing` to false and to true again for another attempt.
 *
 * The library calls back on its own threads, which only post to the GUI thread. The frames take the way of the web
 * view's frames: FrameQueue and WebViewNode (src/webview).
 */
class VideoItem : public QQuickItem {
    Q_OBJECT
    Q_PROPERTY(bool available READ isAvailable CONSTANT)
    Q_PROPERTY(uc::video::VideoSource source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(bool playing READ isPlaying WRITE setPlaying NOTIFY playingChanged)
    // not `state`: every QQuickItem has a property of that name
    Q_PROPERTY(PlaybackState playbackState READ playbackState NOTIFY playbackStateChanged)
    Q_PROPERTY(Reason reason READ reason NOTIFY playbackStateChanged)
    // the size of the picture in pixels, 0 x 0 without one
    Q_PROPERTY(QSize sourceSize READ sourceSize NOTIFY sourceSizeChanged)
    Q_PROPERTY(FillMode fillMode READ fillMode WRITE setFillMode NOTIFY fillModeChanged)

 public:
    enum PlaybackState {
        Stopped = UC_VIDEO_STATE_STOPPED,
        Connecting = UC_VIDEO_STATE_CONNECTING,
        Playing = UC_VIDEO_STATE_PLAYING,
        Reconnecting = UC_VIDEO_STATE_RECONNECTING,
        Error = UC_VIDEO_STATE_ERROR,
    };
    Q_ENUM(PlaybackState)

    enum Reason {
        ReasonNone = UC_VIDEO_REASON_NONE,
        ReasonUnreachable = UC_VIDEO_REASON_UNREACHABLE,
        ReasonUnauthorized = UC_VIDEO_REASON_UNAUTHORIZED,
        ReasonCertificate = UC_VIDEO_REASON_CERTIFICATE,
        ReasonNotFound = UC_VIDEO_REASON_NOT_FOUND,
        ReasonFormat = UC_VIDEO_REASON_FORMAT,
        ReasonLost = UC_VIDEO_REASON_LOST,
        ReasonInternal = UC_VIDEO_REASON_INTERNAL,
    };
    Q_ENUM(Reason)

    enum FillMode { Contain, Cover };
    Q_ENUM(FillMode)

    // without a parent parameter: QQuickItem would report its window before itemChange() is overridden
    VideoItem();
    ~VideoItem() override;

    static void registerQmlTypes();
    // whether the items can play; the first call loads the library
    static bool isLibraryAvailable();
    // Replaces the library for the items created from now on.
    static void setFunctionsForTest(const VideoFunctions& functions);

    bool          isAvailable() const { return m_available; }
    VideoSource   source() const { return m_source; }
    void          setSource(const VideoSource& source);
    bool          isPlaying() const { return m_playing; }
    void          setPlaying(bool playing);
    PlaybackState playbackState() const { return m_playbackState; }
    Reason        reason() const { return m_reason; }
    QSize         sourceSize() const { return m_sourceSize; }
    FillMode      fillMode() const { return m_fillMode; }
    void          setFillMode(FillMode fillMode);

 signals:
    void sourceChanged();
    void playingChanged();
    void playbackStateChanged();
    void sourceSizeChanged();
    void fillModeChanged();

 protected:
    QSGNode* updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData* data) override;
    void     itemChange(ItemChange change, const ItemChangeData& value) override;
    void     releaseResources() override;

 private:
    // callbacks on a thread of the library
    static void onStateCb(uc_video* player, uint32_t session, int state, int reason, void* user);
    static void onFrameCb(uc_video* player, uint32_t session, void* user);

    void updatePlayback();
    void open();
    void stop();
    void takeFrame();
    void releaseFrames(const QVector<void*>& frames);
    void setPlaybackState(int state, int reason);
    void setSourceSize(const QSize& size);

    const bool          m_available;
    uc_video*           m_player = nullptr;
    uint32_t            m_session = 0;  // 0: not playing
    webview::FrameQueue m_frames;

    VideoSource   m_source;
    bool          m_playing = false;
    PlaybackState m_playbackState = Stopped;
    Reason        m_reason = ReasonNone;
    QSize         m_sourceSize{0, 0};
    FillMode      m_fillMode = Contain;

    QMetaObject::Connection m_frameSwappedConnection;
    QMetaObject::Connection m_windowVisibleConnection;
};

}  // namespace video
}  // namespace uc

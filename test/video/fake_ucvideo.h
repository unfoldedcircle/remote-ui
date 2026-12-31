// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QImage>
#include <QStringList>
#include <thread>

#include "video/videoitem.h"

// A fake libucvideo. Its callbacks come on another thread, like those of the library. It keeps the data of one player,
// the last one that was created.
namespace fake {

struct Frame {
    uc_video_frame frame;  // first: the library's handle
    QImage         image;
};

struct State {
    int                apiVersion = UC_VIDEO_API_VERSION;
    uc_video_callbacks callbacks{};
    void*              user = nullptr;
    uint32_t           session = 0;
    int                opened = 0;
    int                closed = 0;
    int                freed = 0;
    int                liveFrames = 0;
    Frame*             next = nullptr;
    QStringList        source;  // the strings of the last uc_video_open()
    uc_video_source    options{};
};

inline State s;

inline int apiVersion() {
    return s.apiVersion;
}

inline uc_video* create(void*, const uc_video_callbacks* callbacks, void* user) {
    s.callbacks = *callbacks;
    s.user = user;
    return reinterpret_cast<uc_video*>(&s);
}

inline int open(uc_video*, const uc_video_source* source) {
    s.options = *source;
    s.source.clear();
    for (const char* text : {source->url, source->username, source->password, source->token, source->header_name,
                             source->header_value, source->certificate_sha256}) {
        s.source.append(text ? QString::fromUtf8(text) : QStringLiteral("-"));
    }
    ++s.opened;
    return static_cast<int>(++s.session);
}

inline void close(uc_video*) {
    ++s.closed;
}

inline void destroy(uc_video*) {
    ++s.freed;
}

inline void releaseFrame(const uc_video_frame* frame) {
    if (frame) {
        --s.liveFrames;
        delete reinterpret_cast<const Frame*>(frame);
    }
}

inline const uc_video_frame* acquireFrame(uc_video*) {
    Frame* frame = s.next;
    s.next = nullptr;
    return frame ? &frame->frame : nullptr;
}

inline uc::video::VideoFunctions functions() {
    uc::video::VideoFunctions f;
    f.api_version = &apiVersion;
    f.create = &create;
    f.open = &open;
    f.close = &close;
    f.destroy = &destroy;
    f.acquire_frame = &acquireFrame;
    f.release_frame = &releaseFrame;
    return f;
}

inline void state(int state, int reason = UC_VIDEO_REASON_NONE, uint32_t session = s.session) {
    std::thread([=] { s.callbacks.state(nullptr, session, state, reason, s.user); }).join();
}

// a picture with a red left and a blue right half
inline void picture(int width, int height) {
    auto* frame = new Frame{{}, QImage(width, height, QImage::Format_RGBA8888)};
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            frame->image.setPixelColor(x, y, x < width / 2 ? Qt::red : Qt::blue);
        }
    }
    frame->frame.width = width;
    frame->frame.height = height;
    frame->frame.pixels = frame->image.constBits();
    frame->frame.stride = frame->image.bytesPerLine();
    ++s.liveFrames;
    s.next = frame;
    std::thread([] { s.callbacks.frame(nullptr, s.session, s.user); }).join();
}

}  // namespace fake

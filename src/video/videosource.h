// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QMetaType>
#include <QString>

#include "../webview/webviewsite.h"
#include "uc_video.h"

namespace uc {
namespace video {

/**
 * What a VideoStream item plays. QML hands it over as one value and can't read it: the address and the login are
 * secrets, never log them.
 */
struct VideoSource {
    QString              url;                        // as the library gets it, "{token}" included
    int                  type = UC_VIDEO_TYPE_AUTO;  // UC_VIDEO_TYPE_*
    int                  stillInterval = 0;          // seconds between two still pictures; 0: the library's default
    webview::WebViewSite access;                     // only its login and its certificate exception are used

    bool operator==(const VideoSource& other) const {
        return url == other.url && type == other.type && stillInterval == other.stillInterval && access == other.access;
    }
};

}  // namespace video
}  // namespace uc

Q_DECLARE_METATYPE(uc::video::VideoSource)

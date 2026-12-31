/* remote-ui copy of uc_video.h of the firmware's libucvideo library (Unfolded OS): the libucvideo ABI contract. Keep it identical to the library's header apart from this line; UC_VIDEO_API_VERSION is checked at runtime. */
/*
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2026 Unfolded Circle ApS
 *
 * libucvideo: a player for the live picture of a network camera with a plain C ABI.
 *
 * A player connects to one address, connects again when the connection is lost, and hands the newest decoded picture to
 * the embedding user interface. The work is done by a GStreamer pipeline in the process of the host.
 *
 * Supported now: MJPEG over HTTP(S), and a still JPEG picture which is loaded again. RTSP and HLS addresses are
 * accepted and answered with the state ERROR, reason FORMAT.
 *
 * Compatibility
 * =============
 * UC_VIDEO_API_VERSION is bumped on every incompatible change. A host which loads the library with dlopen() compares
 * uc_video_api_version() with the value it was compiled with. These changes keep the version:
 *  - New functions, and new values of the constants. A host treats an unknown reason like UC_VIDEO_REASON_INTERNAL and
 *    ignores an unknown state.
 *  - New fields at the end of uc_video_callbacks and uc_video_source. The host zero-initialises both structs and sets
 *    struct_size; missing fields count as 0.
 *  - A meaning for the reserved fields of uc_video_frame, where 0 always means "none". The struct never grows.
 * dlclose() has no effect: the library stays loaded.
 *
 * Sessions
 * ========
 * uc_video_open() starts a session and returns its number (1, 2, ...). A player has at most one: opening again ends the
 * previous session, like uc_video_close(). Every callback carries the number of its session. A host which forwards
 * callbacks to its own thread drops those of a session it has ended in the meantime.
 *
 *   CONNECTING -> PLAYING <-> RECONNECTING -> ERROR
 *        \___________________/\________________/
 *   any of them -> STOPPED, after the session was ended
 *
 *  - CONNECTING: from uc_video_open() to the first picture, or to the first failure.
 *  - PLAYING: a picture has arrived; it is announced right after this state.
 *  - RECONNECTING, with a reason: the connection failed, or no picture came for 5 seconds. The library connects again
 *    by itself, with pauses from 1 to 8 seconds. The last picture remains valid.
 *  - ERROR, with a reason: the library has given up, because the server refused the credentials, its certificate isn't
 *    trusted, there is no usable picture at the address, or because it failed for 30 seconds. To try again, the host
 *    opens the source again.
 *  - STOPPED: the session has closed its connection. Normally within a fraction of a second. Not reported after
 *    uc_video_free().
 *
 * Threading rules
 * ===============
 *  1. No function of this header waits for the network or a decoder. All are thread-safe and can be called from a user
 *     interface thread. uc_video_free() must be the last use of the player.
 *  2. Callbacks come on a thread of the library. Those of one player never overlap.
 *  3. A callback must return at once, and must not wait for another thread of the host. It typically posts an event to
 *     the user interface thread. It may call every function of this header, also uc_video_free().
 *  4. After uc_video_open(), uc_video_close() or uc_video_free() has returned, no callback of the previous session runs
 *     or will start, except the state STOPPED. All functions with a player wait for a callback that is running at the
 *     moment, so a host must not hold a lock which its own callbacks take while it calls them.
 *
 * Pictures
 * ========
 * The library keeps only the newest picture. The frame callback tells that there is one; it carries no data.
 * The host calls uc_video_acquire_frame(), in the callback or later, on any thread (Qt: updatePaintNode()). The picture
 * then belongs to the host: it remains valid and unchanged until uc_video_release_frame(), also after the session or
 * the player has ended. A picture which the host doesn't take is replaced by the next one.
 *
 * With an EGLDisplay the GPU converts the picture, and egl_image is an EGLImage on this display. The library has its
 * own GL context; the host needs none in common with it. It binds the image to a texture of its own, as RGBA with the
 * top row first: glEGLImageTargetTexture2DOES (GL_TEXTURE_2D, egl_image). The picture is complete, there is nothing to
 * wait for. The library destroys the image after uc_video_release_frame(), and draws a later picture into the same
 * memory. So the host first releases a picture when the GPU has stopped reading it: when the next one is on the screen
 * (Qt: after QQuickWindow::frameSwapped). It must not call eglDestroyImage().
 *
 * A picture which is never released keeps its memory, 4 bytes per pixel, and the GL context. It doesn't stop the
 * stream.
 */
#ifndef UC_VIDEO_H
#define UC_VIDEO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define UC_VIDEO_API_VERSION 1

#if defined(__GNUC__)
#define UC_VIDEO_EXPORT __attribute__ ((visibility ("default")))
#else
#define UC_VIDEO_EXPORT
#endif

/* A player. */
typedef struct uc_video uc_video;

/* States, see "Sessions". */
enum {
    UC_VIDEO_STATE_STOPPED = 0,
    UC_VIDEO_STATE_CONNECTING = 1,
    UC_VIDEO_STATE_PLAYING = 2,
    UC_VIDEO_STATE_RECONNECTING = 3,
    UC_VIDEO_STATE_ERROR = 4
};

/* Reasons of RECONNECTING and ERROR; NONE with every other state. */
enum {
    UC_VIDEO_REASON_NONE = 0,
    UC_VIDEO_REASON_UNREACHABLE = 1,  /* no connection, no answer, a server fault (HTTP 5xx), or no picture yet */
    UC_VIDEO_REASON_UNAUTHORIZED = 2, /* the server refused the credentials, or wants some (HTTP 401, 403, 407) */
    UC_VIDEO_REASON_CERTIFICATE = 3,  /* the TLS certificate isn't trusted, and no exception applies */
    UC_VIDEO_REASON_NOT_FOUND = 4,    /* the server doesn't know the address (other HTTP 4xx), or redirects it (3xx) */
    UC_VIDEO_REASON_FORMAT = 5,       /* unknown or unsupported stream or picture format, or a picture too large */
    UC_VIDEO_REASON_LOST = 6,         /* the connection ended, or no more pictures came */
    UC_VIDEO_REASON_INTERNAL = 7      /* a fault of the installation, e.g. a missing GStreamer plugin */
};

/* Stream types. */
enum {
    UC_VIDEO_TYPE_AUTO = 0,     /* MJPEG or SNAPSHOT, from the first bytes of the answer */
    UC_VIDEO_TYPE_MJPEG = 1,    /* multipart/x-mixed-replace */
    UC_VIDEO_TYPE_SNAPSHOT = 2, /* a still JPEG picture, loaded again every still_interval seconds */
    UC_VIDEO_TYPE_RTSP = 3,     /* not supported yet */
    UC_VIDEO_TYPE_HLS = 4       /* not supported yet */
};

/* Authentication methods. */
enum {
    UC_VIDEO_AUTH_NONE = 0,
    UC_VIDEO_AUTH_BASIC = 1,  /* username, password: answers a Basic and a Digest request of the server */
    UC_VIDEO_AUTH_BEARER = 2, /* token: "Authorization: Bearer <token>" */
    UC_VIDEO_AUTH_HEADER = 3, /* header_name, header_value: a header of the request */
    UC_VIDEO_AUTH_URL = 4     /* token: replaces every "{token}" in url */
};

/*
 * What to play. The library copies everything during uc_video_open(). Strings are UTF-8 and may be NULL. The library
 * doesn't check them: the host checks the input of its user.
 * Redirects are not followed, so the credentials only reach the server of url.
 */
typedef struct uc_video_source {
    uint32_t struct_size;           /* sizeof(uc_video_source) */
    int type;                       /* UC_VIDEO_TYPE_* */
    const char *url;                /* required */
    int still_interval;             /* seconds between two still pictures; 0: 5 */
    int auth;                       /* UC_VIDEO_AUTH_* */
    const char *username;           /* BASIC */
    const char *password;           /* BASIC */
    const char *token;              /* BEARER, URL */
    const char *header_name;        /* HEADER */
    const char *header_value;       /* HEADER */
    int allow_invalid_certificate;  /* 1: accept every certificate; ignored with certificate_sha256 */
    const char *certificate_sha256; /* accept an invalid certificate with this SHA-256 fingerprint of the DER leaf
                                     * certificate: hexadecimal, with or without ":" */
} uc_video_source;

/* A picture, allocated by the library. This layout doesn't change within an API version. */
typedef struct uc_video_frame {
    int width, height;     /* pixels, each at most 1920; can change from one picture to the next */
    void *egl_image;       /* EGLImageKHR on the display of uc_video_new(); NULL without one */
    const void *pixels;    /* without a display: the bytes R, G, B, A (always 255) for each pixel, top row first, as
                            * glTexImage2D(GL_RGBA, GL_UNSIGNED_BYTE) and QImage::Format_RGBA8888 take them */
    int stride;            /* bytes from one row of pixels to the next */
    uint32_t reserved[13]; /* 0 */
} uc_video_frame;

/* Callbacks of a player, see "Threading rules". Each may be NULL. */
typedef struct uc_video_callbacks {
    uint32_t struct_size; /* sizeof(uc_video_callbacks) */
    /* The state (UC_VIDEO_STATE_*) or the reason (UC_VIDEO_REASON_*) has changed. */
    void (*state) (uc_video *player, uint32_t session, int state, int reason, void *user);
    /* There is a new picture for uc_video_acquire_frame(). */
    void (*frame) (uc_video *player, uint32_t session, void *user);
} uc_video_callbacks;

/* UC_VIDEO_API_VERSION of the library. */
UC_VIDEO_EXPORT int uc_video_api_version (void);

/* The release of the library, e.g. "0.1.0". Static string. */
UC_VIDEO_EXPORT const char *uc_video_library_version (void);

/* Creates a player; user is passed to every callback. NULL if callbacks is NULL or has a wrong struct_size.
 * egl_display is the initialised EGLDisplay of the host, the same for all players of the process, and valid until its
 * end; the host releases its pictures and frees its players before it calls exit(). NULL: the pictures are pixels in
 * memory, converted by the processor. That is slow, and meant for tests. */
UC_VIDEO_EXPORT uc_video *uc_video_new (void *egl_display, const uc_video_callbacks *callbacks, void *user);

/* Ends the current session and starts one with source. Returns its number, greater than 0; what happens next is
 * reported by the state callback. Returns -1, and changes nothing, without a url or with a wrong struct_size. */
UC_VIDEO_EXPORT int uc_video_open (uc_video *player, const uc_video_source *source);

/* Ends the session. No effect without one. */
UC_VIDEO_EXPORT void uc_video_close (uc_video *player);

/* Ends the session and frees the player. NULL is allowed. */
UC_VIDEO_EXPORT void uc_video_free (uc_video *player);

/* The newest picture of the current session, if the host hasn't taken it yet, otherwise NULL. */
UC_VIDEO_EXPORT const uc_video_frame *uc_video_acquire_frame (uc_video *player);

/* Gives a picture back. NULL is allowed. */
UC_VIDEO_EXPORT void uc_video_release_frame (const uc_video_frame *frame);

#ifdef __cplusplus
}
#endif

#endif /* UC_VIDEO_H */

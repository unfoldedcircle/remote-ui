// Copyright (c) 2026 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QImage>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExpression>
#include <QQuickItemGrabResult>
#include <QQuickView>
#include <QScopedPointer>
#include <QtTest>
#include <thread>

#include "video/videoitem.h"

using uc::video::VideoFunctions;
using uc::video::VideoItem;
using uc::video::VideoSource;
using uc::webview::WebViewSite;

// A fake libucvideo with one player. Its callbacks come on another thread, like those of the library.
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

State s;

int apiVersion() {
    return s.apiVersion;
}

uc_video* create(void*, const uc_video_callbacks* callbacks, void* user) {
    s.callbacks = *callbacks;
    s.user = user;
    return reinterpret_cast<uc_video*>(&s);
}

int open(uc_video*, const uc_video_source* source) {
    s.options = *source;
    s.source.clear();
    for (const char* text : {source->url, source->username, source->password, source->token, source->header_name,
                             source->header_value, source->certificate_sha256}) {
        s.source.append(text ? QString::fromUtf8(text) : QStringLiteral("-"));
    }
    ++s.opened;
    return static_cast<int>(++s.session);
}

void close(uc_video*) {
    ++s.closed;
}

void destroy(uc_video*) {
    ++s.freed;
}

void releaseFrame(const uc_video_frame* frame) {
    if (frame) {
        --s.liveFrames;
        delete reinterpret_cast<const Frame*>(frame);
    }
}

const uc_video_frame* acquireFrame(uc_video*) {
    Frame* frame = s.next;
    s.next = nullptr;
    return frame ? &frame->frame : nullptr;
}

VideoFunctions functions() {
    VideoFunctions f;
    f.api_version = &apiVersion;
    f.create = &create;
    f.open = &open;
    f.close = &close;
    f.destroy = &destroy;
    f.acquire_frame = &acquireFrame;
    f.release_frame = &releaseFrame;
    return f;
}

void state(int state, int reason = UC_VIDEO_REASON_NONE, uint32_t session = s.session) {
    std::thread([=] { s.callbacks.state(nullptr, session, state, reason, s.user); }).join();
}

// a picture with a red left and a blue right half
void picture(int width, int height) {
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

class testVideoItem : public QObject {
    Q_OBJECT

 private slots:
    void initTestCase();
    void init();
    void missingLibrary();
    void otherApiVersion();
    void playsWhileVisible();
    void states();
    void options_data();
    void options();
    void pictures();
    void qml();
    void sourceIsNoTextInQml();

 private:
    VideoItem* playingItem(QQuickWindow* view);
};

void testVideoItem::initTestCase() {
    QQuickWindow::setSceneGraphBackend(QSGRendererInterface::Software);
    VideoItem::registerQmlTypes();
}

void testVideoItem::init() {
    fake::s = fake::State();
    VideoItem::setFunctionsForTest(fake::functions());
}

// a 100 x 100 item which plays
VideoItem* testVideoItem::playingItem(QQuickWindow* view) {
    view->resize(100, 100);
    view->show();
    auto* item = new VideoItem();
    item->setParent(view);
    item->setParentItem(view->contentItem());
    item->setSize(QSizeF(100, 100));
    VideoSource source;
    source.url = QStringLiteral("http://camera.example/live");
    item->setSource(source);
    item->setPlaying(true);
    return item;
}

void testVideoItem::missingLibrary() {
    VideoItem::setFunctionsForTest(VideoFunctions());
    QQuickWindow view;
    VideoItem*   item = playingItem(&view);
    QVERIFY(!item->isAvailable());
    QCOMPARE(item->playbackState(), VideoItem::Stopped);
}

void testVideoItem::otherApiVersion() {
    fake::s.apiVersion = UC_VIDEO_API_VERSION + 1;
    QQuickWindow view;
    VideoItem*   item = playingItem(&view);
    QVERIFY(!item->isAvailable());
    QCOMPARE(fake::s.opened, 0);
}

void testVideoItem::playsWhileVisible() {
    QQuickWindow view;
    VideoItem*   item = playingItem(&view);
    QVERIFY(item->isAvailable());
    QCOMPARE(fake::s.opened, 1);

    item->setVisible(false);
    QCOMPARE(fake::s.closed, 1);
    item->setVisible(true);
    QCOMPARE(fake::s.opened, 2);

    view.hide();
    QCOMPARE(fake::s.closed, 2);
    view.show();
    QCOMPARE(fake::s.opened, 3);

    item->setPlaying(false);
    QCOMPARE(fake::s.closed, 3);
    item->setPlaying(true);
    QCOMPARE(fake::s.opened, 4);

    VideoSource source = item->source();
    item->setSource(source);
    QCOMPARE(fake::s.opened, 4);
    source.url += QLatin1Char('2');
    item->setSource(source);
    QCOMPARE(fake::s.closed, 4);
    QCOMPARE(fake::s.opened, 5);

    delete item;
    QCOMPARE(fake::s.freed, 1);
}

void testVideoItem::states() {
    QQuickWindow view;
    VideoItem*   item = playingItem(&view);
    QSignalSpy   changed(item, &VideoItem::playbackStateChanged);

    fake::state(UC_VIDEO_STATE_CONNECTING);
    QCOMPARE(item->playbackState(), VideoItem::Stopped);  // posted, not set on the thread of the library
    QTRY_COMPARE(item->playbackState(), VideoItem::Connecting);
    fake::state(UC_VIDEO_STATE_ERROR, UC_VIDEO_REASON_UNAUTHORIZED);
    QTRY_COMPARE(item->playbackState(), VideoItem::Error);
    QCOMPARE(item->reason(), VideoItem::ReasonUnauthorized);

    // values of a later library
    fake::state(99);
    fake::state(UC_VIDEO_STATE_RECONNECTING, 99);
    QTRY_COMPARE(item->playbackState(), VideoItem::Reconnecting);
    QCOMPARE(item->reason(), VideoItem::ReasonInternal);
    QCOMPARE(changed.count(), 3);

    item->setPlaying(false);
    QCOMPARE(item->playbackState(), VideoItem::Stopped);
    QCOMPARE(item->reason(), VideoItem::ReasonNone);

    // a late callback of the session before
    item->setPlaying(true);
    fake::state(UC_VIDEO_STATE_ERROR, UC_VIDEO_REASON_LOST, fake::s.session - 1);
    QCoreApplication::processEvents();
    QCOMPARE(item->playbackState(), VideoItem::Stopped);
}

void testVideoItem::options_data() {
    using Auth = WebViewSite::Auth;
    QTest::addColumn<int>("auth");
    QTest::addColumn<int>("expected");
    QTest::addColumn<QStringList>("strings");  // user name, password, token, header name, header value
    const QString none = QStringLiteral("-");
    QTest::newRow("none") << int(Auth::None) << int(UC_VIDEO_AUTH_NONE) << QStringList{none, none, none, none, none};
    QTest::newRow("basic") << int(Auth::Basic) << int(UC_VIDEO_AUTH_BASIC)
                           << QStringList{"me", "s3cret", none, none, none};
    QTest::newRow("bearer") << int(Auth::Bearer) << int(UC_VIDEO_AUTH_BEARER)
                            << QStringList{none, none, "s3cret", none, none};
    QTest::newRow("header") << int(Auth::Header) << int(UC_VIDEO_AUTH_HEADER)
                            << QStringList{none, none, none, "X-Key", "s3cret"};
    QTest::newRow("url") << int(Auth::Url) << int(UC_VIDEO_AUTH_URL) << QStringList{none, none, "s3cret", none, none};
}

void testVideoItem::options() {
    QFETCH(int, auth);
    QFETCH(int, expected);
    QFETCH(QStringList, strings);

    QQuickWindow view;
    VideoItem*   item = playingItem(&view);
    VideoSource  source;
    source.url = QStringLiteral("https://camera.example/{token}/live?a=%2F");
    source.type = UC_VIDEO_TYPE_SNAPSHOT;
    source.stillInterval = 7;
    source.access.setAuth(static_cast<WebViewSite::Auth>(auth), "me", "s3cret", "X-Key");
    source.access.setTlsException(QString(), true);
    item->setSource(source);
    QCOMPARE(fake::s.source, QStringList{source.url} + strings + QStringList{"-"});
    QCOMPARE(fake::s.options.auth, expected);
    QCOMPARE(fake::s.options.type, int(UC_VIDEO_TYPE_SNAPSHOT));
    QCOMPARE(fake::s.options.still_interval, 7);
    QCOMPARE(fake::s.options.allow_invalid_certificate, 1);

    const QString sha256(64, QLatin1Char('a'));
    source.access.setTlsException(sha256, true);
    item->setSource(source);
    QCOMPARE(fake::s.source.last(), sha256);
    QCOMPARE(fake::s.options.allow_invalid_certificate, 0);
}

void testVideoItem::pictures() {
    QQuickWindow view;
    VideoItem*   item = playingItem(&view);
    // the offscreen platform has no QQuickWindow::grabWindow() for the software scene graph
    const auto colour = [item](int x, int y) {
        const auto grab = item->grabToImage();
        return QSignalSpy(grab.data(), &QQuickItemGrabResult::ready).wait() ? grab->image().pixelColor(x, y) : QColor();
    };

    // contain: 100 x 50 in the middle
    fake::picture(40, 20);
    QTRY_COMPARE(item->sourceSize(), QSize(40, 20));
    QTRY_COMPARE(colour(5, 50), QColor(Qt::red));
    QCOMPARE(colour(95, 50), QColor(Qt::blue));
    QCOMPARE(colour(50, 20).alpha(), 0);

    // cover: the middle of the picture on the whole item
    item->setFillMode(VideoItem::Cover);
    QTRY_COMPARE(colour(5, 2), QColor(Qt::red));
    QCOMPARE(colour(95, 97), QColor(Qt::blue));

    // only the picture on the screen is kept
    for (int i = 0; i < 5; ++i) {
        fake::picture(20, 20);
        QTRY_COMPARE(fake::s.liveFrames, 1);
        QVERIFY(!fake::s.next);
    }
    QCOMPARE(item->sourceSize(), QSize(20, 20));

    item->setPlaying(false);
    QCOMPARE(fake::s.liveFrames, 0);
    QVERIFY(item->sourceSize().isEmpty());
    QTRY_COMPARE(colour(5, 50).alpha(), 0);
}

void testVideoItem::qml() {
    VideoSource source;
    source.url = QStringLiteral("http://camera.example/live");
    QQuickView view;
    view.rootContext()->setContextProperty("entitySource", QVariant::fromValue(source));
    QQmlComponent component(view.engine());
    component.setData(
        "import QtQuick 2.15\nimport UC.Video 1.0\n"
        "VideoStream { width: 100; height: 100; source: entitySource; playing: true; fillMode: VideoStream.Cover\n"
        "  property bool failed: playbackState === VideoStream.Error && reason === VideoStream.ReasonNotFound }",
        QUrl());
    QScopedPointer<QObject> object(component.create(view.rootContext()));
    QVERIFY2(object, qPrintable(component.errorString()));
    qobject_cast<QQuickItem*>(object.data())->setParentItem(view.contentItem());
    view.show();
    QCOMPARE(fake::s.source.first(), source.url);
    fake::state(UC_VIDEO_STATE_ERROR, UC_VIDEO_REASON_NOT_FOUND);
    QTRY_VERIFY(object->property("failed").toBool());
}

// what console.log() and an error message of QML could show
void testVideoItem::sourceIsNoTextInQml() {
    VideoSource source;
    source.url = QStringLiteral("http://camera.example/s3cret");
    source.access.setAuth(WebViewSite::Auth::Bearer, QString(), "s3cret");
    QQmlEngine engine;
    engine.rootContext()->setContextProperty("source", QVariant::fromValue(source));
    QQmlExpression expression(engine.rootContext(), nullptr, "'' + source + JSON.stringify(source)");
    const QString  text = expression.evaluate().toString();
    QVERIFY(!text.isEmpty());
    QVERIFY2(!text.contains("s3cret"), qPrintable(text));
}

QTEST_MAIN(testVideoItem)
#include "test_video_item.moc"

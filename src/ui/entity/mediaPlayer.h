// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

/**
 * @see https://github.com/unfoldedcircle/core-api/blob/main/doc/entities/entity_media_player.md
 */
#include <QColor>
#include <QElapsedTimer>
#include <QImage>
#include <QMetaObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPointer>
#include <QSet>
#include <QSharedPointer>
#include <QThreadPool>
#include <QTimer>
#include <atomic>

#include "../../core/structs.h"
#include "entity.h"

namespace uc {
namespace ui {
namespace entity {

class MediaPlayerFeatures : public QObject {
    Q_GADGET

 public:
    enum Enum {
        On_off,
        Toggle,
        Volume,
        Volume_up_down,
        Mute_toggle,
        Mute,
        Unmute,
        Play_pause,
        Stop,
        Next,
        Previous,
        Fast_forward,
        Rewind,
        Repeat,
        Shuffle,
        Seek,
        Media_duration,
        Media_position,
        Media_title,
        Media_artist,
        Media_album,
        Media_image_url,
        Media_type,
        Dpad,
        Numpad,
        Home,
        Menu,
        Context_menu,
        Guide,
        Info,
        Color_buttons,
        Channel_switcher,
        Select_source,
        Select_sound_mode,
        Eject,
        Open_close,
        Audio_track,
        Subtitle,
        Record,
        Settings,
        Browse_media,
        Search_media,
        Search_media_classes,
        Search_media_filters,
        Play_media,
        Play_media_action,
        Clear_playlist,
        Press_and_hold
    };
    Q_ENUM(Enum)
};

class MediaPlayerAttributes : public QObject {
    Q_GADGET

 public:
    enum Enum {
        State,
        Volume,
        Muted,
        Media_duration,
        Media_position,
        Media_type,
        Media_image_url,
        Media_title,
        Media_artist,
        Media_album,
        Repeat,
        Shuffle,
        Source,
        Source_list,
        Sound_mode,
        Sound_mode_list,
        Media_id,
        Media_playlist,
        Search_media_classes
    };
    Q_ENUM(Enum)
};

class MediaPlayerStates : public QObject {
    Q_OBJECT

 public:
    enum Enum { Unavailable = 0, Unknown, On, Off, Playing, Paused, Standby, Buffering };
    Q_ENUM(Enum)

    static QString getTranslatedString(Enum state) {
        switch (state) {
            case Enum::Unavailable:
                return QCoreApplication::translate("Media player state", "Unavailable");
            case Enum::Unknown:
                return QCoreApplication::translate("Media player state", "Unknown");
            case Enum::On:
                //: Device state: switched on. Not the preposition "on".
                return QCoreApplication::translate("Media player state", "On");
            case Enum::Off:
                //: Device state: switched off.
                return QCoreApplication::translate("Media player state", "Off");
            case Enum::Playing:
                //: Media player state: playback is running.
                return QCoreApplication::translate("Media player state", "Playing");
            case Enum::Paused:
                //: Media player state: playback is paused.
                return QCoreApplication::translate("Media player state", "Paused");
            case Enum::Standby:
                //: Media player state: the device is in standby.
                return QCoreApplication::translate("Media player state", "Standby");
            case Enum::Buffering:
                //: Media player state: buffering before playback continues.
                return QCoreApplication::translate("Media player state", "Buffering");
            default:
                return Util::convertEnumToString<Enum>(state);
        }
    }
};

class MediaPlayerCommands : public QObject {
    Q_GADGET

 public:
    enum Enum {
        On,
        Off,
        Toggle,
        Play_pause,
        Stop,
        Previous,
        Next,
        Fast_forward,
        Rewind,
        Seek,
        Volume,
        Volume_up,
        Volume_down,
        Mute_toggle,
        Mute,
        Unmute,
        Repeat,
        Shuffle,
        Channel_up,
        Channel_down,
        Cursor_up,
        Cursor_down,
        Cursor_left,
        Cursor_right,
        Cursor_enter,
        Digit_0,
        Digit_1,
        Digit_2,
        Digit_3,
        Digit_4,
        Digit_5,
        Digit_6,
        Digit_7,
        Digit_8,
        Digit_9,
        Function_red,
        Function_green,
        Function_yellow,
        Function_blue,
        Home,
        Menu,
        Context_menu,
        Guide,
        Info,
        Back,
        Select_source,
        Select_sound_mode,
        Record,
        My_recordings,
        Live,
        Eject,
        Open_close,
        Audio_track,
        Subtitle,
        Settings,
        Search,
        Play_media,
        Clear_playlist,
        Browse_media,
        Search_media,
        Search_media_classes
    };
    Q_ENUM(Enum)
};

class MediaPlayerDeviceClass : public QObject {
    Q_GADGET

 public:
    enum Enum { Receiver, Set_top_box, Speaker, Streaming_box, Tv };
    Q_ENUM(Enum)
};

class MediaPlayerRepeatMode : public QObject {
    Q_GADGET

 public:
    enum Enum { OFF, ALL, ONE };
    Q_ENUM(Enum)
};

class MediaClass : public QObject {
    Q_GADGET

 public:
    enum Enum {
        Album, App, Artist, Channel, Composer, Directory, Episode, Game, Genre,
        Image, Movie, Music, Playlist, Podcast, Radio, Season, Track, Tv_show, Url, Video
    };
    Q_ENUM(Enum)
};

class MediaContentType : public QObject {
    Q_GADGET

 public:
    enum Enum {
        Album, App, Apps, Artist, Channel, Channels, Composer, Episode, Game, Genre,
        Image, Movie, Music, Playlist, Podcast, Radio, Season, Track, Tv_show, Url, Video
    };
    Q_ENUM(Enum)
};

class MediaPlayAction : public QObject {
    Q_GADGET

 public:
    enum Enum { PLAY_NOW, PLAY_NEXT, ADD_TO_QUEUE };
    Q_ENUM(Enum)
};

class MediaPlayer : public Base {
    Q_OBJECT

    Q_PROPERTY(int volume READ getVolume NOTIFY volumeChanged)
    Q_PROPERTY(bool muted READ getMuted NOTIFY mutedChanged)
    Q_PROPERTY(int mediaDuration READ getMediaDuration NOTIFY mediaDurationChanged)
    Q_PROPERTY(int mediaPosition READ getMediaPosition NOTIFY mediaPositionChanged)
    Q_PROPERTY(QString mediaType READ getMediaType NOTIFY mediaTypeChanged)
    Q_PROPERTY(QString mediaImageUrl READ getMediaImageUrl NOTIFY mediaImageUrlChanged)
    Q_PROPERTY(QString mediaImage READ getMediaImage NOTIFY mediaImageChanged)
    Q_PROPERTY(QColor mediaImageColor READ getMediaImageColor NOTIFY mediaImageColorChanged)
    Q_PROPERTY(QString mediaTitle READ getMediaTitle NOTIFY mediaTitleChanged)
    Q_PROPERTY(QString mediaArtist READ getMediaArtist NOTIFY mediaArtistChanged)
    Q_PROPERTY(QString mediaAlbum READ getMediaAlbum NOTIFY mediaAlbumChanged)
    Q_PROPERTY(bool shuffleIsOn READ getShuffle NOTIFY shuffleChanged)
    Q_PROPERTY(int repeatMode READ getRepeat NOTIFY repeatChanged)
    Q_PROPERTY(QString source READ getSource NOTIFY sourceChanged)
    Q_PROPERTY(QStringList sourceList READ getSourceList NOTIFY sourceListChanged)
    //    Q_PROPERTY(TODO soundMode READ getSoundMode NOTIFY soundModeChanged)
    //    Q_PROPERTY(TODO soundModeList READ getSoundModeList NOTIFY soundModeListChanged)
    Q_PROPERTY(QString mediaId READ getMediaId NOTIFY mediaIdChanged)
    Q_PROPERTY(QString mediaPlaylist READ getMediaPlaylist NOTIFY mediaPlaylistChanged)
    Q_PROPERTY(QStringList searchMediaClasses READ getSearchMediaClasses NOTIFY searchMediaClassesChanged)

    // options
    Q_PROPERTY(int volumeSteps READ getVolumeSteps NOTIFY volumeStepsChanged)

 public:
    explicit MediaPlayer(const QString &id, QVariantMap nameI18n, const QString &language, const QString &icon,
                         const QString &area, const QString &deviceClass, const QStringList &features, bool enabled,
                         QVariantMap attributes, QVariantMap options, const QString &integrationId, QObject *parent);
    ~MediaPlayer();

    int         getVolume() { return m_volume; }
    bool        getMuted() { return m_muted; }
    int         getMediaDuration() { return m_mediaDuration; }
    int         getMediaPosition() { return m_mediaPosition; }
    QString         getMediaType() { return m_mediaType; }
    QString     getMediaImageUrl() { return m_mediaImageUrl; }
    QString     getMediaImage() { return m_mediaImage; }
    QColor      getMediaImageColor() { return m_mediaImageColor; }
    QString     getMediaTitle() { return m_mediaTitle; }
    QString     getMediaArtist() { return m_mediaArtist; }
    QString     getMediaAlbum() { return m_mediaAlbum; }
    bool        getShuffle() { return m_shuffle; }
    int         getRepeat() { return m_repeat; }
    QString     getSource() { return m_source; }
    QStringList getSourceList() { return m_sourceList; }
    QString     getMediaId() { return m_mediaId; }
    QString     getMediaPlaylist() { return m_mediaPlaylist; }
    QStringList getSearchMediaClasses() { return m_searchMediaClasses; }

    // options
    int getVolumeSteps() { return m_volumeSteps; }

    QString getStateInfo() override { return m_mediaTitle; }

    Q_INVOKABLE void turnOn() override;
    Q_INVOKABLE void turnOff() override;
    Q_INVOKABLE void toggle();
    Q_INVOKABLE void playPause();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void next();
    Q_INVOKABLE void fastForward();
    Q_INVOKABLE void rewind();
    Q_INVOKABLE void seek(int mediaPosition);
    Q_INVOKABLE void setVolume(int volume);
    Q_INVOKABLE void volumeUp();
    Q_INVOKABLE void volumeDown();
    Q_INVOKABLE void muteToggle();
    Q_INVOKABLE void mute();
    Q_INVOKABLE void unmute();
    Q_INVOKABLE void repeat();
    Q_INVOKABLE void shuffle();
    Q_INVOKABLE void channelUp();
    Q_INVOKABLE void channelDown();
    Q_INVOKABLE void cursorUp();
    Q_INVOKABLE void cursorDown();
    Q_INVOKABLE void cursorLeft();
    Q_INVOKABLE void cursorRight();
    Q_INVOKABLE void cursorEnter();
    Q_INVOKABLE void digit0();
    Q_INVOKABLE void digit1();
    Q_INVOKABLE void digit2();
    Q_INVOKABLE void digit3();
    Q_INVOKABLE void digit4();
    Q_INVOKABLE void digit5();
    Q_INVOKABLE void digit6();
    Q_INVOKABLE void digit7();
    Q_INVOKABLE void digit8();
    Q_INVOKABLE void digit9();
    Q_INVOKABLE void functionRed();
    Q_INVOKABLE void functionGreen();
    Q_INVOKABLE void functionYellow();
    Q_INVOKABLE void functionBlue();
    Q_INVOKABLE void home();
    Q_INVOKABLE void menu();
    Q_INVOKABLE void contextMenu();
    Q_INVOKABLE void guide();
    Q_INVOKABLE void info();
    Q_INVOKABLE void back();
    Q_INVOKABLE void selectSource(const QString &source);
    Q_INVOKABLE void record();
    Q_INVOKABLE void myRecordings();
    Q_INVOKABLE void live();
    Q_INVOKABLE void eject();
    Q_INVOKABLE void openClose();
    Q_INVOKABLE void audioTrack();
    Q_INVOKABLE void subtitle();
    Q_INVOKABLE void settings();
    //    Q_INVOKABLE void selectSoundMode(const QString &soundMode);

    Q_INVOKABLE void playMedia(const QString &mediaId, const QString &mediaType,
                               const QString &action = QString());
    Q_INVOKABLE void clearPlaylist();
    /**
     * Asks for the content of a media folder. Returns the id of the request, which the result and the error
     * carry as well, so that the browser can tell which page an answer belongs to; -1 if nothing was sent.
     */
    Q_INVOKABLE int  browseMedia(const QString &mediaId = QString(), const QString &mediaType = QString(),
                                 int limit = 10, int page = 1);
    Q_INVOKABLE void searchMedia(const QString &query,
                                 const QString &mediaId = QString(),
                                 const QString &mediaType = QString(),
                                 const QStringList &mediaClasses = QStringList(),
                                 int limit = 10, int page = 1);

    void sendCommand(MediaPlayerCommands::Enum cmd, QVariantMap params);
    void sendCommand(MediaPlayerCommands::Enum cmd);
    void sendSimpleCommand(QString command);

    /**
     * @brief A physical button whose short press is mapped to a command of this media player in an activity. The
     * screen forwards the press, the auto-repeats and the release of its ButtonNavigation handlers; the entity decides
     * what is sent and emits it with command().
     *
     * A command that is held (isHoldCommand()), without a long-press mapping, sends nothing on the press: released
     * before the first auto-repeat it is sent once (a tap), an auto-repeat starts the hold instead. Every other
     * mapping sends its command on the press.
     *
     * @param button the physical button, e.g. "DPAD_UP"
     * @param cmdId the short-press `cmd_id`
     * @param params the short-press `params`
     * @param hasLongPress the button also has a long-press mapping. ButtonNavigation then calls the press at the
     * release and never an auto-repeat.
     */
    Q_INVOKABLE void mappedButtonPressed(const QString &button, const QString &cmdId, const QVariantMap &params,
                                         bool hasLongPress);
    /**
     * @brief An auto-repeat of a held mapped button: a command that is held (isHoldCommand()) is sent with
     * `press: true`, any other command is sent again as configured.
     */
    Q_INVOKABLE void mappedButtonRepeated(const QString &button, const QString &cmdId, const QVariantMap &params);
    /**
     * @brief The release of a mapped button: ends a held command with `media_player.stop_send` and its `command`, or
     * sends the tap that waited for the release.
     */
    Q_INVOKABLE void mappedButtonReleased(const QString &button, const QString &cmdId, const QVariantMap &params,
                                          bool hasLongPress);

    /**
     * @return the `cmd_id` a physical button sends on the media player's own screen, or an empty string for a button
     * the screen doesn't map to a command that can be held. The screen uses it for the mappedButton functions of a
     * media player with the feature `press_and_hold`.
     */
    Q_INVOKABLE QString screenButtonCommand(const QString &button);

    /**
     * @brief A finger on a page button of an activity whose command goes to this media player.
     *
     * Nothing is sent: a touch can still turn into a page swipe, and a tap is sent by the button itself at the release.
     * If the command is held (isHoldCommand()), the hold starts kTouchHoldDelayMs after the touch-down with
     * touchHoldStarted() and the auto-repeats of a held mapped button (mappedButtonRepeated()), one every
     * kTouchRepeatPeriodMs. A hold ends at the latest after kTouchHoldMaxMs. A touch on another page button first
     * cancels the current one.
     *
     * @param touchId identifies the page button, never a physical button name
     * @param cmdId the button's `cmd_id`
     * @param params the button's `params`
     */
    Q_INVOKABLE void touchPressed(const QString &touchId, const QString &cmdId, const QVariantMap &params);
    /**
     * @brief The finger was lifted: a started hold ends like the release of a held mapped button.
     * @return true if this touch had a hold, ended now or before (cancelTouch(), the hold limit): the button must not
     * send its tap
     */
    Q_INVOKABLE bool touchReleased(const QString &touchId);
    /**
     * @brief The touch turned into a page swipe before its hold started, or its button disappeared: a started hold
     * ends like a release, and no tap is sent.
     */
    Q_INVOKABLE void touchCanceled(const QString &touchId);
    /**
     * @brief Ends the touch hold, whichever button it belongs to. Touch input is discarded from now on (low power, a
     * blocking wait), so the button would never see its release.
     */
    void cancelTouch();

    // Touch hold of a page button: the same timing as the one of a remote entity and as the key repeat.
    static constexpr int kTouchHoldDelayMs = 600;
    static constexpr int kTouchRepeatPeriodMs = 150;
    // A failsafe: a touch hold whose release is lost must not last forever. A physical button has no limit.
    static constexpr int kTouchHoldMaxMs = 30000;

    // shortens the hold limit, for unit tests only
    void setTouchHoldMaxMs(int ms) { m_touchHoldMaxMs = ms; }
    bool updateAttribute(const QString &attribute, QVariant data) override;
    bool updateOptions(QVariant data) override;

    void onLanguageChangedTypeSpecific() override;

 public slots:
    void onBrowseMediaRequested(int requestId);
    void onBrowseMediaResult(int requestId, const core::BrowseMediaItem &media, const core::Pagination &pagination);
    void onMediaBrowseError(int requestId, int code, const QString &message);

    /**
     * @brief Remembers which search request the UI is waiting for.
     *
     * A live search sends one request per keystroke and every one of them installs its own response
     * handler, so a slow answer to an earlier term can arrive after a later one. Only the answer to the
     * most recent request is passed on to QML, the others are dropped.
     */
    void onSearchMediaRequested(int requestId);
    void onSearchMediaResult(int requestId, const QList<core::BrowseMediaItem> &items,
                             const core::Pagination &pagination);
    void onSearchMediaError(int requestId, int code, const QString &message);

 signals:
    void volumeStepsChanged();
    void volumeChanged();
    void mutedChanged();
    void mediaDurationChanged();
    void mediaPositionChanged();
    void mediaTypeChanged();
    void mediaImageUrlChanged();
    void mediaImageChanged();
    void mediaImageColorChanged();
    void mediaTitleChanged();
    void mediaArtistChanged();
    void mediaAlbumChanged();
    void shuffleChanged();
    void repeatChanged();
    void sourceChanged();
    void sourceListChanged();
    void soundModeChanged();
    void soundModeListChanged();
    void addToActivities(QString entityId);
    void removeFromActivities(QString entityId);
    // outgoing — caught by EntityController
    void browseMediaRequested(const QString &entityId, QVariantMap params);
    void searchMediaRequested(const QString &entityId, QVariantMap params);
    // incoming — results back to QML
    void mediaIdChanged();
    void mediaPlaylistChanged();
    void searchMediaClassesChanged();
    void browseMediaResult(int requestId, QVariantMap media, QVariantMap pagination);
    void searchMediaResult(QVariantList items, QVariantMap pagination);
    // browsing and searching fail independently: a failed search must not discard the browsed page
    void mediaBrowseError(int requestId, int code, QString message);
    // the touch on a page button became a hold: its first press request is being sent
    void touchHoldStarted(const QString &touchId);
    void searchMediaError(int code, QString message);

 private:
    // a command a held button sends in the press-and-hold mode: a command without params or a simple command of a
    // media player with the feature `press_and_hold`, but not a power command
    bool isHoldCommand(const QString &cmdId, const QVariantMap &params);

    void onTouchTimer();
    // ends the current touch; returns whether its hold had started
    bool endTouch();

    // the mapped buttons that are held: an auto-repeat was sent, the release has to stop it
    QSet<QString> m_heldButtons;

    // the page button touched now, if its command is held, and that command
    QString       m_touchId;
    QString       m_touchCommand;
    bool          m_touchHeld = false;
    QTimer        m_touchTimer;
    QElapsedTimer m_touchHeldFor;
    int           m_touchHoldMaxMs = kTouchHoldMaxMs;
    // a touch whose hold ended before its release: its release must not send a tap
    QString m_touchEndedHoldId;

    int                         m_volume;
    bool                        m_muted;
    int                         m_mediaDuration;
    int                         m_mediaPosition;
    QString                     m_mediaType;
    QString                     m_mediaImageUrl;
    QString                     m_mediaImage;
    QString                     m_mediaImageCacheKey;
    QColor                      m_mediaImageColor;
    QString                     m_mediaTitle;
    QString                     m_mediaArtist;
    QString                     m_mediaAlbum;
    bool                        m_shuffle;
    MediaPlayerRepeatMode::Enum m_repeat;
    QString                     m_source;
    QStringList                 m_sourceList;
    QString                     m_mediaId;
    QString                     m_mediaPlaylist;
    QStringList                 m_searchMediaClasses;

    // request id of the search the UI is waiting for, -1 if none is pending
    int m_activeSearchRequestId = -1;
    // id of the browse request that was just sent, set by the controller while browseMedia() emits the request
    int m_lastBrowseRequestId = -1;

    // options
    void applyOptions(const QVariantMap& options);

    int         m_volumeSteps;
    QStringList m_simpleCommands;

    static QVariantMap browseItemToVariant(const core::BrowseMediaItem &item);
    static QVariantMap paginationToVariant(const core::Pagination &p);

 private:
    QTimer m_positionTimer;

    QNetworkAccessManager m_nam;
    void                  getMediaImageColor(QString imageUrl, quint64 requestId);
    void                  clearMediaImageState();
    void                  processMediaImageAsync(const QString &imageUrl, const QByteArray &imageData,
                                                 quint64 requestId, const QString &dataUrl = QString());
    void                  applyProcessedMediaImage(const QString &imageUrl, quint64 requestId,
                                                   const QImage &mediaImage, const QColor &mediaImageColor,
                                                   bool success);
    int                   m_mediaImageDownloadTries = 0;
    // Counts the artwork requests, only the newest one is applied. Shared with the workers of the thread pool,
    // which read it to stop early: it outlives this object, so a worker never touches the object itself.
    QSharedPointer<std::atomic<quint64>> m_mediaImageProcessingRequestId =
        QSharedPointer<std::atomic<quint64>>::create(0);

 private slots:
    void onPositionTimerTimeout();
    void onSslErrors(QNetworkReply *reply, const QList<QSslError> &errors);
    void onNetworkError(QNetworkReply::NetworkError error);
    void onNetworkRequestFinished(QNetworkReply *reply);
};

}  // namespace entity
}  // namespace ui
}  // namespace uc

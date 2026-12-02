// Copyright (c) 2022-2023 Unfolded Circle ApS and/or its affiliates. <hello@unfoldedcircle.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QBuffer>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QSize>
#include <QSortFilterProxyModel>
#include <QTimer>

#include "../config/config.h"
#include "../core/core.h"
#include "../hardware/hardwareModel.h"
#include "colors.h"
#include "entity/entityController.h"
#include "entity/webviewController.h"
#include "fonts.h"
#include "group/groupController.h"
#include "homeScreen.h"
#include "inputController.h"
#include "notification.h"
#include "onboardingController.h"
#include "page/pages.h"
#include "profile/profile.h"
#include "profile/profiles.h"
#include "resources.h"
#include "soundEffects.h"

using uc::hw::HardwareModel;

namespace uc {
namespace ui {

class Controller : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool editMode READ getEditMode WRITE setEditMode NOTIFY editModeChanged)
    Q_PROPERTY(bool keyNavigationEnabled READ getKeyNavigationEnabled CONSTANT)
    // keyNavigationEnabled while the keypad is in use (see InputController::keypadActive): the
    // condition for rendering a keypad selection
    Q_PROPERTY(bool keyNavigationActive READ getKeyNavigationActive NOTIFY keyNavigationActiveChanged)
    Q_PROPERTY(bool showRegulatoryInfo READ getShowRegulatoryInfo CONSTANT)
    Q_PROPERTY(bool coreConnected READ getCoreConnected NOTIFY coreConnectedChanged)
    Q_PROPERTY(bool rotateScreen READ getRotateScreen CONSTANT)
    // the firmware provides libucwebview and the WebView item (UC.WebView) can show pages
    Q_PROPERTY(bool webViewAvailable READ isWebViewAvailable CONSTANT)
    Q_PROPERTY(double globalBrightness READ getGlobalBrightness NOTIFY globalBrightnessChanged)

    Q_PROPERTY(double ratio READ ratio CONSTANT)
    Q_PROPERTY(int width READ width CONSTANT)
    Q_PROPERTY(int height READ height CONSTANT)
    Q_PROPERTY(int cornerRadiusSmall READ getCornerRadiusSmall CONSTANT)
    Q_PROPERTY(int cornerRadiusLarge READ getCornerRadiusLarge CONSTANT)
    Q_PROPERTY(double disabledOpacity READ getDisabledOpacity CONSTANT)

    // an unavailable entity and a configuration error (docs/design-system.md, section 7)
    Q_PROPERTY(int unavailableMarkSize READ getUnavailableMarkSize CONSTANT)
    Q_PROPERTY(double unavailableOpacity READ getUnavailableOpacity CONSTANT)
    Q_PROPERTY(double unavailableLabelOpacity READ getUnavailableLabelOpacity CONSTANT)

    // slider items on activity pages (docs/design-system.md, section 7)
    Q_PROPERTY(int sliderTrackThin READ getSliderTrackThin CONSTANT)
    Q_PROPERTY(int sliderTrackThinPressed READ getSliderTrackThinPressed CONSTANT)
    Q_PROPERTY(int sliderBarRadius READ getSliderBarRadius CONSTANT)
    Q_PROPERTY(int sliderCursorWidth READ getSliderCursorWidth CONSTANT)
    Q_PROPERTY(QSize sliderGripSize READ getSliderGripSize CONSTANT)
    Q_PROPERTY(QSize sliderTickSize READ getSliderTickSize CONSTANT)
    Q_PROPERTY(int sliderButtonSize READ getSliderButtonSize CONSTANT)
    Q_PROPERTY(int sliderIconSize READ getSliderIconSize CONSTANT)
    Q_PROPERTY(int sliderAnimationDuration READ getSliderAnimationDuration CONSTANT)

    Q_PROPERTY(QTime time READ getTime NOTIFY timeChanged)
    /// The text of a home page's large clock: hours and minutes, never the meridiem, empty until the time is known.
    Q_PROPERTY(QString largeClockText READ getLargeClockText NOTIFY largeClockTextChanged)
    /// Where a room's scene pictures are read from, as a URL base. The scenes are compiled in;
    /// UC_SCENE_DIR points it at a directory instead, which is how a new scene set is tried out.
    Q_PROPERTY(QString sceneDir READ getSceneDir CONSTANT)
    /// SPIKE: the scenes found there, by id. spike-assets/make-scenes.py makes them.
    Q_PROPERTY(QStringList scenes READ getScenes CONSTANT)

    Q_PROPERTY(bool isConnecting READ getIsConnecting NOTIFY isConnectingChanged)
    Q_PROPERTY(bool isOnboarding READ getIsOnboarding NOTIFY isOnboardingChanged)
    Q_PROPERTY(bool showHelp READ getShowHelp WRITE setShowHelp NOTIFY showHelpChanged)

    Q_PROPERTY(Profiles* profiles READ getProfiles CONSTANT)
    Q_PROPERTY(Profile* profile READ getProfile NOTIFY profileChanged)
    Q_PROPERTY(Pages* pages READ getPages CONSTANT)

    Q_PROPERTY(InputController* inputController READ getInputController CONSTANT)
    Q_PROPERTY(Notification* notification READ getNotification CONSTANT)

 public:
    explicit Controller(HardwareModel::Enum model, int width, int height, QQmlApplicationEngine* engine, Config* config,
                        core::Api* core, QObject* parent = nullptr);
    ~Controller();

    /**
     * @brief Initialises the UI controller. Can only be called after the main.qml file is loaded
     */
    void init();

 public:
    // Q_PROPERTY methods
    bool   getEditMode() { return m_editMode; }
    void   setEditMode(bool editMode);
    bool   getKeyNavigationEnabled();
    bool   getKeyNavigationActive() { return getKeyNavigationEnabled() && m_inputController.keypadActive(); }
    bool   getShowRegulatoryInfo();
    bool   getCoreConnected() { return m_coreConnected; }
    bool   getRotateScreen() { return m_rotateScreen; }
    bool   isWebViewAvailable() const;
    double getGlobalBrightness() { return m_globalBrightness; }

    double ratio() { return m_ratio; }
    int    width() { return m_width; }
    int    height() { return m_height; }

    int getCornerRadiusSmall() { return 8; }
    int getCornerRadiusLarge() { return 22; }
    double getDisabledOpacity() { return 0.4; }

    int    getUnavailableMarkSize() { return 30; }
    double getUnavailableOpacity() { return 0.15; }
    double getUnavailableLabelOpacity() { return 0.5; }

    int    getSliderTrackThin() { return 14; }
    int    getSliderTrackThinPressed() { return 28; }
    int    getSliderBarRadius() { return 16; }
    int    getSliderCursorWidth() { return 22; }
    QSize  getSliderGripSize() { return QSize(4, 24); }
    QSize  getSliderTickSize() { return QSize(2, 10); }
    int    getSliderButtonSize() { return 60; }
    int    getSliderIconSize() { return 40; }
    int    getSliderAnimationDuration() { return 200; }

    QTime   getTime() { return m_time; }
    QString getLargeClockText() { return homeScreen::largeClockText(m_time, m_config->getClock24h()); }
    QString getSceneDir() {
        const QString path = QString::fromLocal8Bit(qgetenv("UC_SCENE_DIR"));
        return path.isEmpty() ? QStringLiteral("qrc:/scenes") : QStringLiteral("file://") + path;
    }

    /// The same place as a file path, for reading the directory and the index rather than an image.
    QString sceneRoot() {
        const QString path = QString::fromLocal8Bit(qgetenv("UC_SCENE_DIR"));
        return path.isEmpty() ? QStringLiteral(":/scenes") : path;
    }

    /**
     * @brief The scenes in UC_SCENE_DIR, by id: "scene-dolomites.jpg" is the id "dolomites".
     *
     * A scene needs its foreground cut-out as well, so one without it is not offered - half a scene
     * draws a clock with nothing in front of it, which is the one thing the effect is for.
     */
    /**
     * @brief How bright a scene is where it matters, 0..1: "sky" is the band the clock stands in,
     * "low" the band the now-playing block sits over. From scenes.json, which make-scenes.py writes.
     *
     * casa calls the first one skyLum and switches to lighter chrome under 0.42
     * (casa-v3-scenes.js). Measured here on the cropped band rather than copied, because the crop
     * changes the picture - and it reproduces casa's own numbers to a thousandth.
     */
    Q_INVOKABLE qreal sceneLuminance(const QString& scene, const QString& band) {
        if (m_sceneLuminance.isEmpty()) {
            QFile file(sceneRoot() + QStringLiteral("/scenes.json"));

            if (file.open(QIODevice::ReadOnly)) {
                m_sceneLuminance = QJsonDocument::fromJson(file.readAll()).object();
            }
        }

        // 0 reads as dark, which keeps the light chrome a scene with no entry had before
        return m_sceneLuminance.value(scene).toObject().value(band).toDouble(0.0);
    }

    QStringList getScenes() {
        QStringList ids;
        const QDir dir(sceneRoot());

        // UC_SCENE pins one scene, so a particular picture can be looked at on purpose rather than
        // waited for: with 24 of them, a random pick is no way to check a bright one.
        const QString only = QString::fromLocal8Bit(qgetenv("UC_SCENE"));

        if (!only.isEmpty() && dir.exists(QStringLiteral("scene-%1.jpg").arg(only))) {
            return QStringList{only};
        }

        for (const QString &name : dir.entryList({QStringLiteral("scene-*.jpg")}, QDir::Files, QDir::Name)) {
            const QString id = name.mid(6, name.length() - 10);  // scene-<id>.jpg

            if (dir.exists(QStringLiteral("scene-%1-fg.png").arg(id))) {
                ids.append(id);
            }
        }

        return ids;
    }

    bool getIsConnecting() { return m_isConnecting; }
    bool getIsOnboarding() { return m_isOnboarding; }
    bool getShowHelp() { return m_showHelp; }
    void setShowHelp(bool value);

    Profiles* getProfiles() { return &m_profiles; }
    Profile*  getProfile() { return &m_profile; }
    Pages*    getPages() { return &m_pages; }

    InputController* getInputController() { return &m_inputController; }
    Notification*    getNotification() { return &m_notification; }

 public:
    // QML accesible methods
    Q_INVOKABLE void getProfilesFromCore();
    Q_INVOKABLE int  switchProfile(const QString& profileId, const QString& pin = "");

    Q_INVOKABLE int addProfile(const QString& name, bool restricted = false);
    Q_INVOKABLE int renameProfile(const QString& profileId, const QString& name);
    Q_INVOKABLE int changeProfileIcon(const QString& profileId, const QString& icon);
    Q_INVOKABLE int deleteProfile(const QString& profileId);

    /**
     * @brief The height of a page header, for the QML that draws it: 260 without an activity bar, 440 with one, and
     * 680 with a media image unless this is the home page, whose clock has taken that height.
     */
    Q_INVOKABLE int pageHeaderHeight(bool hasActivityBar, bool hasMediaImage, bool isHomePage) const {
        return homeScreen::headerHeight(hasActivityBar, hasMediaImage, isHomePage);
    }

    Q_INVOKABLE int addPage(const QString& name);
    Q_INVOKABLE int renamePage(const QString& pageId, const QString& name);
    Q_INVOKABLE int deletePage(const QString& pageId);

    Q_INVOKABLE int updatePagePos();
    Q_INVOKABLE int updatePageItems(const QString& pageId);

    // Factory reset
    Q_INVOKABLE void getFactoryResetToken();
    Q_INVOKABLE void factoryReset();
    Q_INVOKABLE void cancelFactoryReset();

    // Notifications
    Q_INVOKABLE void createNotification(const QString& message, bool warning = false);
    Q_INVOKABLE void createActionableNotification(const QString& title, const QString& message,
                                                  const QString& icon = QString(), QJSValue action = QJSValue(),
                                                  const QString& actionLabel = QString());
    Q_INVOKABLE void createActionableWarningNotification(const QString& title, const QString& message,
                                                         const QString& icon = QString(), QJSValue action = QJSValue(),
                                                         const QString& actionLabel = QString());

    // QR code generator
    Q_INVOKABLE QString createQrCode(const QString& message);

    Q_INVOKABLE void setOnboarding(bool value);

    Q_INVOKABLE void setTimeOut(int msec, QJSValue callback);

    // Core communication methods
 public:
    /**
     * @brief Syncs UI with the core, call it only on error
     */
    void syncWithCore();

    void loadProfile(const QString& profileId);
    int  updateProfile(const QString& profileId, const QString& name, const QString& icon = "-1",
                       const QStringList& pages = QStringList({"-1"}));

    void loadPages(const QString& profileId);
    int  updatePage(const QString& pageId, const QString& name, const QString& image, int pos = -1,
                    const QVariantList& items = QVariantList());

 signals:
    void keyNavigationActiveChanged();
    void editModeChanged();
    void configLoaded();
    void coreConnectedChanged();
    void globalBrightnessChanged();
    void timeChanged();
    void largeClockTextChanged();
    void isConnectingChanged();
    void isOnboardingChanged();
    void isNoProfileChanged();
    void showHelpChanged();
    void profilesChanged();
    void profileChanged();
    void profileAdded(bool success, int code = 200);
    void profileSwitch(bool success);
    /**
     * @brief Result of the factory reset token request. Without a token the reset cannot be started.
     */
    void factoryResetTokenReceived(bool success);

 public slots:
    void onCoreConnected();
    void onCoreProblem();
    void onWarning(core::MsgEventTypes::WarningEvent event, bool shutdown, QString message);

    void onBrightnessChanged(int brightness);

    void onProfileIdChanged();
    void onNoCurrentProfileFound();
    void onClockTimerTimeOut();

    void onIntegrationIsConnecting(bool value);
    void onIntegrationError(QString name, QString id);

    void onProfileAdded(QString profileId, core::Profile profile);
    void onProfileChanged(QString profileId, core::Profile profile);
    void onProfileDeleted(QString profileId);

    void onPageAdded(QString profileId, core::Page page);
    void onPageChanged(QString profileId, core::Page page);
    void onPageDeleted(QString profileId, QString pageId);

    void onEntityDeleted(QString entityId);
    void onGroupDeleted(QString profileId, QString groupId);

    void onIntegrationDeleted(QString integrationId);

    void onActivityAdded(QString entityId);
    void onActivityRemoved(QString entityId);

    // the activity bar of every page: the running activities and playing media players on the page or in its groups
    void updatePageActivities();

 private:
    QQmlApplicationEngine* m_engine;
    Config*                m_config;
    core::Api*             m_core;

    HardwareModel::Enum m_model;
    Colors              m_colors;
    Resources           m_resources;
    Fonts               m_fonts;

    bool m_editMode = false;

    Profiles m_profiles;
    Profile  m_profile;
    Pages    m_pages;
    // id of the newest page list request, answers to older ones are ignored
    int m_pagesRequestId = -1;

    bool m_coreConnected = false;
    bool m_isConnecting = false;
    bool m_isOnboarding = false;
    bool m_showHelp = false;

    double m_ratio = 1;
    int    m_width;
    int    m_height;
    bool   m_rotateScreen = false;
    double m_globalBrightness = 0;

    QTimer m_clockTimer;
    QTime       m_time;
    QJsonObject m_sceneLuminance;

    QFontDatabase m_fontDatabase;
    bool          loadFont(const QString& path);

    static QString factoryResetNotStartedMsg() {
        return tr("The factory reset could not be started. Please try again.");
    }

 private:
    /**
     * @brief get a QML object, you need to have objectName property of the QML object set to be able to use this
     * @param nodes
     * @param name
     * @return QML object
     */
    QObject* getQMLObject(QList<QObject*> nodes, const QString& name);

    /**
     * @brief get a QML object
     * @param name
     * @return QML object
     */
    QObject* getQMLObject(const QString& name);

    SoundEffects*         m_soundEffects;
    InputController       m_inputController;
    Notification          m_notification;
    EntityController*     m_entityController;
    WebViewController*    m_webViewController;
    GroupController*      m_groupController;
    OnboardingController* m_onboardingController = nullptr;

    QString m_factoryResetToken;
};

}  // namespace ui
}  // namespace uc

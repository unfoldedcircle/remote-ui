project (testUi LANGUAGES CXX)

include_directories(
    ../../src
    ../..
    ../../3rd-party/QR-Code-generator/cpp/
)

find_package(QT NAMES Qt5 Qt6 COMPONENTS Gui Qml WebSockets Test REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Gui Qml WebSockets Test REQUIRED)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# the core response handler templates use generic lambdas
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing(true)

add_executable (testCoverEntity
    "test_cover_entity.cpp"
    "../../src/ui/entity/cover.cpp"
    "../../src/ui/entity/entityScreens.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testCoverEntity
         COMMAND testCoverEntity)

target_link_libraries(testCoverEntity
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Test
    )

add_executable (testSensorEntity
    "test_sensor_entity.cpp"
    "../../src/ui/entity/sensor.cpp"
    "../../src/ui/entity/valueFormat.cpp"
    "../../src/ui/entity/entityScreens.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testSensorEntity
         COMMAND testSensorEntity)

target_link_libraries(testSensorEntity
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Test
    )

add_executable (testNumberEntity
    "test_number_entity.cpp"
    "../../src/ui/entity/number.cpp"
    "../../src/ui/entity/valueFormat.cpp"
    "../../src/ui/entity/entityScreens.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testNumberEntity
         COMMAND testNumberEntity)

target_link_libraries(testNumberEntity
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Test
    )

add_executable (testSliderStyle
    "test_slider_style.cpp"
    "../../src/ui/entity/sliderStyle.cpp"
    "../../src/ui/entity/valueFormat.cpp"
    "../../src/ui/entity/entityScreens.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testSliderStyle
         COMMAND testSliderStyle)

target_link_libraries(testSliderStyle
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Test
    )

add_executable (testSwitchEntity
    "test_switch_entity.cpp"
    "../../src/ui/entity/switch.cpp"
    "../../src/ui/entity/entityScreens.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testSwitchEntity
         COMMAND testSwitchEntity)

target_link_libraries(testSwitchEntity
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Test
    )

add_executable (testRemoteEntity
    "test_remote_entity.cpp"
    "../../src/ui/entity/holdableEntity.cpp"
    "../../src/ui/entity/remote.cpp"
    "../../src/ui/entity/entityScreens.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testRemoteEntity
         COMMAND testRemoteEntity)

target_link_libraries(testRemoteEntity
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Test
    )

add_executable (testMediaPlayerEntity
    "test_media_player_entity.cpp"
    "../../src/ui/entity/holdableEntity.cpp"
    "../../src/ui/entity/mediaPlayer.cpp"
    "../../src/ui/entity/mediaPosition.cpp"
    "../../src/ui/entity/entityScreens.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/ui/imageDecoder.cpp"
    "../../src/ui/mediaImageProvider.cpp"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testMediaPlayerEntity
         COMMAND testMediaPlayerEntity)

target_link_libraries(testMediaPlayerEntity
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Quick
    Qt5::Test
    )

add_executable (testUiModels
    "test_models.cpp"
    "../../src/ui/page/pages.cpp"
    "../../src/ui/page/page.cpp"
    "../../src/ui/page/pageItem.cpp"
    "../../src/ui/profile/profiles.cpp"
    # header only: contains the Q_OBJECT class moc has to process
    "../../src/ui/profile/profile.h"
    "../../src/ui/group/group.cpp"
    "../../src/ui/group/groupItem.cpp"
    "../../src/ui/notification.cpp"
    "../../src/core/core.cpp"
    # header only: contains the Q_GADGET enums moc has to process
    "../../src/core/enums.h"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testUiModels
         COMMAND testUiModels)

# The icon fallback depends on what the embedded icon font can draw, so the test compiles the
# icon resources in (font + mapping + fallback mapping).
add_executable (testIconFont
    "test_icon_font.cpp"
    "../../src/ui/iconFont.cpp"
    "../../src/ui/resources.cpp"
    "../../src/ui/imageDecoder.cpp"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    # util.cpp generates QR codes
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    "../../resources/qrc/icons.qrc"
    )

add_test(NAME testIconFont
         COMMAND testIconFont)

target_link_libraries(testIconFont
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Test
    )

target_link_libraries(testUiModels
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::WebSockets
    Qt5::Test
    )

add_executable (testCommandRetryPolicy
    "test_command_retry_policy.cpp"
    "../../src/ui/entity/commandRetryPolicy.cpp"
    )

add_test(NAME testCommandRetryPolicy
         COMMAND testCommandRetryPolicy)

target_link_libraries(testCommandRetryPolicy
    PUBLIC
    Qt5::Core
    Qt5::Test
    )

add_executable (testMediaPosition
    "test_media_position.cpp"
    "../../src/ui/entity/mediaPosition.cpp"
    )

add_test(NAME testMediaPosition
         COMMAND testMediaPosition)

target_link_libraries(testMediaPosition
    PUBLIC
    Qt5::Core
    Qt5::Test
    )

# the entity classes are QML items: uc::ui::entity::Light derives from QQuickPaintedItem
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Quick REQUIRED)

add_executable (testLightEntity
    "test_light_entity.cpp"
    "../../src/ui/entity/light.cpp"
    "../../src/ui/entity/entityScreens.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testLightEntity
         COMMAND testLightEntity)

target_link_libraries(testLightEntity
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Quick
    Qt5::Test
    )

add_executable (testEntityController
    "test_entity_controller.cpp"
    "../../src/ui/entity/entityController.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/ui/entity/activity.cpp"
    "../../src/ui/entity/availableEntities.cpp"
    "../../src/ui/entity/button.cpp"
    "../../src/ui/entity/climate.cpp"
    "../../src/ui/entity/commandRetryPolicy.cpp"
    "../../src/ui/entity/configuredEntities.cpp"
    "../../src/ui/entity/cover.cpp"
    "../../src/ui/entity/light.cpp"
    "../../src/ui/entity/macro.cpp"
    "../../src/ui/entity/holdableEntity.cpp"
    "../../src/ui/entity/mediaPlayer.cpp"
    "../../src/ui/entity/mediaPosition.cpp"
    "../../src/ui/entity/number.cpp"
    "../../src/ui/entity/remote.cpp"
    "../../src/ui/entity/select.cpp"
    "../../src/ui/entity/sensor.cpp"
    "../../src/ui/entity/sequenceReadinessReport.cpp"
    "../../src/ui/entity/switch.cpp"
    "../../src/ui/entity/valueFormat.cpp"
    "../../src/ui/entity/voiceAssistant.cpp"
    "../../src/ui/entity/voiceSession.cpp"
    "../../src/ui/entity/videoStream.cpp"
    "../../src/ui/entity/webview.cpp"
    "../../src/ui/entity/webviewButtons.cpp"
    "../../src/webview/webviewsite.cpp"
    "../../src/ui/entity/entities.cpp"
    "../../src/ui/entity/entitiesProxy.cpp"
    "../../src/ui/entity/entityCommandPolicy.cpp"
    "../../src/ui/entity/entityScreens.cpp"
    # header only: contains the Q_GADGET class moc has to process
    "../../src/ui/entity/sequenceStep.h"
    "../../src/ui/imageDecoder.cpp"
    "../../src/ui/mediaImageProvider.cpp"
    "../../src/ui/notification.cpp"
    "../../src/config/config.cpp"
    "../../src/translation/translation.cpp"
    "../../src/core/core.cpp"
    # header only: contains the Q_GADGET enums moc has to process
    "../../src/core/enums.h"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testEntityController
         COMMAND testEntityController)

target_link_libraries(testEntityController
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Quick
    Qt5::WebSockets
    Qt5::Test
    )

add_executable (testConfig
    "test_config.cpp"
    "../../src/ui/entity/entityController.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/ui/entity/activity.cpp"
    "../../src/ui/entity/availableEntities.cpp"
    "../../src/ui/entity/button.cpp"
    "../../src/ui/entity/climate.cpp"
    "../../src/ui/entity/commandRetryPolicy.cpp"
    "../../src/ui/entity/configuredEntities.cpp"
    "../../src/ui/entity/cover.cpp"
    "../../src/ui/entity/light.cpp"
    "../../src/ui/entity/macro.cpp"
    "../../src/ui/entity/holdableEntity.cpp"
    "../../src/ui/entity/mediaPlayer.cpp"
    "../../src/ui/entity/mediaPosition.cpp"
    "../../src/ui/entity/number.cpp"
    "../../src/ui/entity/remote.cpp"
    "../../src/ui/entity/select.cpp"
    "../../src/ui/entity/sensor.cpp"
    "../../src/ui/entity/sequenceReadinessReport.cpp"
    "../../src/ui/entity/switch.cpp"
    "../../src/ui/entity/valueFormat.cpp"
    "../../src/ui/entity/voiceAssistant.cpp"
    "../../src/ui/entity/voiceSession.cpp"
    "../../src/ui/entity/videoStream.cpp"
    "../../src/ui/entity/webview.cpp"
    "../../src/ui/entity/webviewButtons.cpp"
    "../../src/webview/webviewsite.cpp"
    "../../src/ui/entity/entities.cpp"
    "../../src/ui/entity/entitiesProxy.cpp"
    "../../src/ui/entity/entityCommandPolicy.cpp"
    "../../src/ui/entity/entityScreens.cpp"
    # header only: contains the Q_GADGET class moc has to process
    "../../src/ui/entity/sequenceStep.h"
    "../../src/ui/imageDecoder.cpp"
    "../../src/ui/mediaImageProvider.cpp"
    "../../src/ui/notification.cpp"
    "../../src/config/config.cpp"
    "../../src/translation/translation.cpp"
    "../../src/core/core.cpp"
    # header only: contains the Q_GADGET enums moc has to process
    "../../src/core/enums.h"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testConfig
         COMMAND testConfig)

target_link_libraries(testConfig
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Quick
    Qt5::WebSockets
    Qt5::Test
    )

add_executable (testUiEntities
    "test_entities.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/ui/entity/holdableEntity.cpp"
    "../../src/ui/entity/mediaPlayer.cpp"
    "../../src/ui/entity/mediaPosition.cpp"
    "../../src/ui/entity/select.cpp"
    "../../src/ui/imageDecoder.cpp"
    "../../src/ui/mediaImageProvider.cpp"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testUiEntities
         COMMAND testUiEntities)

# the media player downloads its artwork (Network), the artwork cache is a QML image provider (Quick)
target_link_libraries(testUiEntities
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Network
    Qt5::Qml
    Qt5::Quick
    Qt5::Test
    )

add_executable (testEntityCommandPolicy
    "test_entity_command_policy.cpp"
    "../../src/ui/entity/entityCommandPolicy.cpp"
    )

add_test(NAME testEntityCommandPolicy
         COMMAND testEntityCommandPolicy)

target_link_libraries(testEntityCommandPolicy
    PUBLIC
    Qt5::Core
    Qt5::Test
    )

add_executable (testEntitiesStaleResponse
    "test_entities_stale_response.cpp"
    "../../src/ui/entity/entities.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/ui/notification.cpp"
    "../../src/core/core.cpp"
    # header only: contains the Q_GADGET enums moc has to process
    "../../src/core/enums.h"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testEntitiesStaleResponse
         COMMAND testEntitiesStaleResponse)

target_link_libraries(testEntitiesStaleResponse
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::WebSockets
    Qt5::Test
    )

add_executable (testVoiceSession
    "test_voice_session.cpp"
    "../../src/ui/entity/voiceSession.cpp"
    )

add_test(NAME testVoiceSession
         COMMAND testVoiceSession)

target_link_libraries(testVoiceSession
    PUBLIC
    Qt5::Core
    Qt5::Test
    )

# Checks the entity detail screen registry against the device class enums of the entity classes and against
# resources/qrc/main.qrc, so that a screen missing from the qrc fails here and not on the device. The entity
# sources are only compiled for the moc output of their device class enums.
add_executable (testEntityScreens
    "test_entity_screens.cpp"
    "../../src/ui/entity/entityScreens.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/ui/entity/activity.cpp"
    "../../src/ui/entity/button.cpp"
    "../../src/ui/entity/climate.cpp"
    "../../src/ui/entity/cover.cpp"
    "../../src/ui/entity/light.cpp"
    "../../src/ui/entity/macro.cpp"
    "../../src/ui/entity/holdableEntity.cpp"
    "../../src/ui/entity/mediaPlayer.cpp"
    "../../src/ui/entity/mediaPosition.cpp"
    "../../src/ui/entity/number.cpp"
    "../../src/ui/entity/remote.cpp"
    "../../src/ui/entity/select.cpp"
    "../../src/ui/entity/sensor.cpp"
    "../../src/ui/entity/switch.cpp"
    "../../src/ui/entity/valueFormat.cpp"
    "../../src/ui/entity/voiceAssistant.cpp"
    "../../src/ui/entity/voiceSession.cpp"
    "../../src/ui/entity/videoStream.cpp"
    "../../src/ui/entity/webview.cpp"
    "../../src/ui/entity/webviewButtons.cpp"
    "../../src/webview/webviewsite.cpp"
    # header only: contains the Q_OBJECT class moc has to process
    "../../src/ui/entity/sequenceStep.h"
    "../../src/ui/imageDecoder.cpp"
    "../../src/ui/mediaImageProvider.cpp"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

target_compile_definitions(testEntityScreens PRIVATE
    MAIN_QRC="${CMAKE_CURRENT_SOURCE_DIR}/../../resources/qrc/main.qrc"
    ENTITIES_QML_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../../src/qml/components/entities"
    )

add_test(NAME testEntityScreens
         COMMAND testEntityScreens)

target_link_libraries(testEntityScreens
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Quick
    Qt5::WebSockets
    Qt5::Test
    )

add_executable (testGroupController
    "test_group_controller.cpp"
    "../../src/ui/group/groupController.cpp"
    "../../src/ui/group/group.cpp"
    "../../src/ui/group/groupItem.cpp"
    "../../src/ui/notification.cpp"
    "../../src/core/core.cpp"
    # header only: contains the Q_GADGET enums moc has to process
    "../../src/core/enums.h"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testGroupController
         COMMAND testGroupController)

target_link_libraries(testGroupController
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::WebSockets
    Qt5::Test
    )

add_executable (testResources
    "test_resources.cpp"
    "../../src/ui/iconFont.cpp"
    "../../src/ui/resources.cpp"
    "../../src/ui/imageDecoder.cpp"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    # util.cpp generates QR codes
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testResources
         COMMAND testResources)

target_link_libraries(testResources
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Test
    )

add_executable (testDockModels
    "test_dock_models.cpp"
    "../../src/dock/configuredDocks.cpp"
    "../../src/dock/discoveredDocks.cpp"
    "../../src/logging.cpp"
    )

add_test(NAME testDockModels
         COMMAND testDockModels)

target_link_libraries(testDockModels
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Test
    )

find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Network REQUIRED)

add_executable (testVoice
    "test_voice.cpp"
    "../../src/voice.cpp"
    "../../src/core/core.cpp"
    # header only: contains the Q_GADGET enums moc has to process
    "../../src/core/enums.h"
    "../../src/ui/notification.cpp"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testVoice
         COMMAND testVoice)

target_link_libraries(testVoice
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Network
    Qt5::WebSockets
    Qt5::Test
    )

# uc::ui::InputController is a QML item (QQuickItem)
add_executable (testInputController
    "test_input_controller.cpp"
    "../../src/ui/inputController.cpp"
    # header only: contains the Q_GADGET enums moc has to process
    "../../src/core/enums.h"
    # header only: contains the Q_OBJECT class moc has to process
    "../../src/hardware/hardwareModel.h"
    "../../src/logging.cpp"
    )

add_test(NAME testInputController
         COMMAND testInputController)

target_link_libraries(testInputController
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Quick
    Qt5::Test
    )

# The screen stack of the real main.qml: its containers with the real main screen, profile page, settings, an entity
# screen and the charging screen, with the real InputController (offscreen platform)
add_executable (testScreenStack
    "test_screen_stack.cpp"
    "../../resources/qrc/main.qrc"
    # the spinners of the status bar and the entity screen title (loader_small.png)
    "../../resources/qrc/images.qrc"
    "../../src/ui/inputController.cpp"
    "../../src/ui/colors.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/ui/entity/button.cpp"
    "../../src/ui/entity/activity.cpp"
    "../../src/ui/entity/holdableEntity.cpp"
    "../../src/ui/entity/mediaPlayer.cpp"
    "../../src/ui/entity/mediaPosition.cpp"
    "../../src/ui/entity/remote.cpp"
    "../../src/ui/entity/entityScreens.cpp"
    "../../src/ui/imageDecoder.cpp"
    "../../src/ui/mediaImageProvider.cpp"
    # header only: contains the Q_GADGET class moc has to process
    "../../src/ui/entity/sequenceStep.h"
    # header only: contains the Q_OBJECT / Q_GADGET classes moc has to process
    "../../src/ui/fonts.h"
    "../../src/core/enums.h"
    "../../src/hardware/hardwareModel.h"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testScreenStack
         COMMAND testScreenStack)

target_link_libraries(testScreenStack
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Quick
    Qt5::Test
    )

# The real NumberWidget.qml in stepper mode with a real entity::Number (offscreen platform)
add_executable (testNumberWidget
    "test_number_widget.cpp"
    "../../resources/qrc/main.qrc"
    "../../src/ui/colors.cpp"
    "../../src/ui/entity/number.cpp"
    "../../src/ui/entity/valueFormat.cpp"
    "../../src/ui/entity/entityScreens.cpp"
    "../../src/ui/entity/entity.cpp"
    # header only: contains the Q_OBJECT class moc has to process
    "../../src/ui/fonts.h"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testNumberWidget
         COMMAND testNumberWidget)

target_link_libraries(testNumberWidget
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Quick
    Qt5::Test
    )

# The real media widget and media player screens with a real entity::MediaPlayer (offscreen platform)
add_executable (testMediaPlayerControls
    "test_media_player_controls.cpp"
    "../../resources/qrc/main.qrc"
    # the spinner of the screen title (loader_small.png)
    "../../resources/qrc/images.qrc"
    "../../src/ui/colors.cpp"
    "../../src/ui/inputController.cpp"
    "../../src/ui/entity/holdableEntity.cpp"
    "../../src/ui/entity/mediaPlayer.cpp"
    "../../src/ui/entity/mediaPosition.cpp"
    "../../src/ui/entity/entityScreens.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/ui/imageDecoder.cpp"
    "../../src/ui/mediaImageProvider.cpp"
    # header only: contains the Q_OBJECT / Q_GADGET classes moc has to process
    "../../src/ui/fonts.h"
    "../../src/core/enums.h"
    "../../src/hardware/hardwareModel.h"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testMediaPlayerControls
         COMMAND testMediaPlayerControls)

target_link_libraries(testMediaPlayerControls
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Quick
    Qt5::Test
    )

# The colour tokens of the design system: values, the old names as aliases and the contrast pairs.
add_executable (testDesignTokens
    "test_design_tokens.cpp"
    "../../src/ui/colors.cpp"
    )

add_test(NAME testDesignTokens
         COMMAND testDesignTokens)

target_link_libraries(testDesignTokens
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Test
    )

# The type roles of the design system: faces, sizes, the 22 px floor and the light weight only for large text.
add_executable (testTypeRoles
    "test_type_roles.cpp"
    # header only: contains the Q_OBJECT class moc has to process
    "../../src/ui/fonts.h"
    )

add_test(NAME testTypeRoles
         COMMAND testTypeRoles)

target_link_libraries(testTypeRoles
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Test
    )

# Bounded decoding of media artwork and driver images. The SVG cases need the Qt SVG image format
# plugin of the Qt installation and are skipped without it.
add_executable (testImageDecoder
    "test_image_decoder.cpp"
    "../../src/ui/imageDecoder.cpp"
    )

add_test(NAME testImageDecoder
         COMMAND testImageDecoder)

target_link_libraries(testImageDecoder
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Test
    )

# Custom and TV channel icon files: the resource lookup and the custom icon list. Compiles the
# icon resources in for the placeholder glyph.
add_executable (testIconFiles
    "test_icon_files.cpp"
    "../../src/ui/resources.cpp"
    "../../src/ui/imageDecoder.cpp"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    # util.cpp generates QR codes
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    "../../resources/qrc/icons.qrc"
    )

add_test(NAME testIconFiles
         COMMAND testIconFiles)

target_link_libraries(testIconFiles
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Test
    )

add_executable (testWebviewEntity
    "test_webview_entity.cpp"
    "../../src/ui/entity/webview.cpp"
    "../../src/ui/entity/webviewButtons.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/webview/webviewsite.cpp"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testWebviewEntity
         COMMAND testWebviewEntity)

target_link_libraries(testWebviewEntity
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Test
    )

add_executable (testWebviewController
    "test_webview_controller.cpp"
    "../../src/ui/entity/webviewController.cpp"
    "../../src/ui/entity/entityController.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/ui/entity/activity.cpp"
    "../../src/ui/entity/availableEntities.cpp"
    "../../src/ui/entity/button.cpp"
    "../../src/ui/entity/climate.cpp"
    "../../src/ui/entity/commandRetryPolicy.cpp"
    "../../src/ui/entity/configuredEntities.cpp"
    "../../src/ui/entity/cover.cpp"
    "../../src/ui/entity/light.cpp"
    "../../src/ui/entity/macro.cpp"
    "../../src/ui/entity/holdableEntity.cpp"
    "../../src/ui/entity/mediaPlayer.cpp"
    "../../src/ui/entity/mediaPosition.cpp"
    "../../src/ui/entity/number.cpp"
    "../../src/ui/entity/remote.cpp"
    "../../src/ui/entity/select.cpp"
    "../../src/ui/entity/sensor.cpp"
    "../../src/ui/entity/sequenceReadinessReport.cpp"
    "../../src/ui/entity/switch.cpp"
    "../../src/ui/entity/valueFormat.cpp"
    "../../src/ui/entity/voiceAssistant.cpp"
    "../../src/ui/entity/voiceSession.cpp"
    "../../src/ui/entity/videoStream.cpp"
    "../../src/ui/entity/webview.cpp"
    "../../src/ui/entity/webviewButtons.cpp"
    "../../src/webview/webviewsite.cpp"
    "../../src/ui/entity/entities.cpp"
    "../../src/ui/entity/entitiesProxy.cpp"
    "../../src/ui/entity/entityCommandPolicy.cpp"
    "../../src/ui/entity/entityScreens.cpp"
    # header only: contains the Q_GADGET class moc has to process
    "../../src/ui/entity/sequenceStep.h"
    "../../src/ui/imageDecoder.cpp"
    "../../src/ui/mediaImageProvider.cpp"
    "../../src/ui/notification.cpp"
    "../../src/config/config.cpp"
    "../../src/translation/translation.cpp"
    "../../src/core/core.cpp"
    # header only: contains the Q_GADGET enums moc has to process
    "../../src/core/enums.h"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testWebviewController
         COMMAND testWebviewController)

target_link_libraries(testWebviewController
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Quick
    Qt5::WebSockets
    Qt5::Test
    )

add_executable (testToggleFeature
    "test_toggle_feature.cpp"
    "../../src/ui/entity/toggleFeature.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/ui/entity/climate.cpp"
    "../../src/ui/entity/cover.cpp"
    "../../src/ui/entity/light.cpp"
    "../../src/ui/entity/holdableEntity.cpp"
    "../../src/ui/entity/mediaPlayer.cpp"
    "../../src/ui/entity/mediaPosition.cpp"
    "../../src/ui/entity/remote.cpp"
    "../../src/ui/entity/switch.cpp"
    "../../src/ui/entity/entityScreens.cpp"
    "../../src/ui/imageDecoder.cpp"
    "../../src/ui/mediaImageProvider.cpp"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testToggleFeature
         COMMAND testToggleFeature)

target_link_libraries(testToggleFeature
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Quick
    Qt5::WebSockets
    Qt5::Test
    )

add_executable (testColorWheel
    "test_color_wheel.cpp"
    "../../src/ui/entity/colorWheel.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/ui/entity/light.cpp"
    "../../src/ui/entity/switch.cpp"
    "../../src/ui/entity/entityScreens.cpp"
    "../../src/ui/imageDecoder.cpp"
    "../../src/ui/mediaImageProvider.cpp"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testColorWheel
         COMMAND testColorWheel)

target_link_libraries(testColorWheel
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Qml
    Qt5::Quick
    Qt5::WebSockets
    Qt5::Test
    )

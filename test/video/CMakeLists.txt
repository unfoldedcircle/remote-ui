project (testVideo LANGUAGES CXX)

include_directories(
    ../../src
    ../..
    ../../3rd-party/QR-Code-generator/cpp/
)

find_package(QT NAMES Qt5 Qt6 COMPONENTS Core Gui Qml Quick Test REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Core Gui Qml Quick Test REQUIRED)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

enable_testing(true)

# the VideoStream item against a fake libucvideo, rendered with the software scene graph (offscreen platform)
add_executable (testVideoItem
    "test_video_item.cpp"
    "../../src/video/videoitem.cpp"
    "../../src/webview/webviewframequeue.cpp"
    "../../src/webview/webviewinput.cpp"
    "../../src/webview/webviewlibrary.cpp"
    "../../src/webview/webviewsite.cpp"
    "../../src/webview/webviewtexture.cpp"
    "../../src/logging.cpp"
    )

add_test(NAME testVideoItem
         COMMAND testVideoItem)

target_link_libraries(testVideoItem
    PUBLIC
    Qt5::Core
    Qt5::Gui
    # <qpa/qplatformnativeinterface.h> for the EGLDisplay lookup in webviewlibrary.cpp
    Qt5::GuiPrivate
    Qt5::Qml
    Qt5::Quick
    Qt5::Test
    )

# the fullscreen video stream with the fake libucvideo and the real InputController (offscreen platform)
add_executable (testVideoScreen
    "test_video_screen.cpp"
    "../../resources/qrc/main.qrc"
    "../../src/video/videoitem.cpp"
    "../../src/webview/webviewframequeue.cpp"
    "../../src/webview/webviewinput.cpp"
    "../../src/webview/webviewlibrary.cpp"
    "../../src/webview/webviewsite.cpp"
    "../../src/webview/webviewtexture.cpp"
    "../../src/ui/entity/entity.cpp"
    "../../src/ui/entity/videoStream.cpp"
    # the states are those of a web view
    "../../src/ui/entity/webview.cpp"
    "../../src/ui/entity/webviewButtons.cpp"
    "../../src/ui/inputController.cpp"
    "../../src/ui/colors.cpp"
    # header only: contains the Q_OBJECT / Q_GADGET classes moc has to process
    "../../src/ui/fonts.h"
    "../../src/core/enums.h"
    "../../src/hardware/hardwareModel.h"
    "../../src/util.cpp"
    "../../src/logging.cpp"
    "../../3rd-party/QR-Code-generator/cpp/qrcodegen.cpp"
    )

add_test(NAME testVideoScreen
         COMMAND testVideoScreen)

target_link_libraries(testVideoScreen
    PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::GuiPrivate
    Qt5::Qml
    Qt5::Quick
    Qt5::Test
    )

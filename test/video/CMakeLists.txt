project (testVideo LANGUAGES CXX)

include_directories(
    ../../src
)

find_package(QT NAMES Qt5 Qt6 COMPONENTS Core Gui Qml Quick Test REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Core Gui Qml Quick Test REQUIRED)

set(CMAKE_AUTOMOC ON)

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

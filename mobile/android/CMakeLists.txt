cmake_minimum_required(VERSION 3.21)
project(OpenAstroLinkMobileAndroid VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Qml Quick Network WebSockets)
qt_standard_project_setup(REQUIRES 6.4)

qt_add_executable(oal-mobile-android
    main.cpp
    ../shared/mobile_oal_client.cpp
    ../shared/mobile_oal_client.h
    ../shared/live_frame_item.cpp
    ../shared/live_frame_item.h
)

target_include_directories(oal-mobile-android PRIVATE ../shared)
target_link_libraries(oal-mobile-android PRIVATE
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::Network Qt6::WebSockets)

qt_add_qml_module(oal-mobile-android
    URI OpenAstroLink.Mobile.Android
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/ConnectPage.qml
        qml/DashboardPage.qml
        qml/LiveViewPage.qml
)

set_target_properties(oal-mobile-android PROPERTIES
    QT_ANDROID_PACKAGE_NAME "link.openastro.mobile"
    QT_ANDROID_APP_NAME "OpenAstroLink"
    QT_ANDROID_VERSION_NAME "0.1.0"
    QT_ANDROID_VERSION_CODE 1
    QT_ANDROID_MIN_SDK_VERSION 28
    QT_ANDROID_TARGET_SDK_VERSION 36
    QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
)

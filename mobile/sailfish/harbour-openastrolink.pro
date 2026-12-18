TEMPLATE = app
TARGET = harbour-openastrolink
CONFIG += sailfishapp c++11
QT += core gui qml quick network websockets

SOURCES += \
    main.cpp \
    ../shared/mobile_oal_client.cpp \
    ../shared/live_frame_item.cpp

HEADERS += \
    ../shared/mobile_oal_client.h \
    ../shared/live_frame_item.h

INCLUDEPATH += ../shared

OTHER_FILES += \
    qml/Main.qml \
    qml/ConnectPage.qml \
    qml/DashboardPage.qml \
    qml/LiveViewPage.qml \
    qml/SlewButton.qml \
    harbour-openastrolink.desktop \
    rpm/harbour-openastrolink.yaml \
    rpm/harbour-openastrolink.spec

# Sailfish/Harbour install layout
target.path = /usr/bin
qml.files = qml/*
qml.path = /usr/share/harbour-openastrolink/qml
desktop.files = harbour-openastrolink.desktop
desktop.path = /usr/share/applications
INSTALLS += target qml desktop

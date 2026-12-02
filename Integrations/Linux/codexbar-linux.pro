QT += core gui widgets quick qml quickcontrols2 network svg
unix: QT += dbus
CONFIG += c++17
unix: CONFIG += console
win32: CONFIG += windows
CONFIG -= app_bundle
TARGET = codexbar-linux
win32: TARGET = CodexBar
SOURCES += main.cpp DesktopController.cpp
HEADERS += DesktopController.h Platform.h
RESOURCES += desktop.qrc provider_icons
provider_icons.files = $$files($$PWD/../../Sources/CodexBar/Resources/ProviderIcon-*.svg)
provider_icons.prefix = /logos
provider_icons.base = $$PWD/../../Sources/CodexBar/Resources
!msvc: QMAKE_CXXFLAGS += -Wall -Wextra
msvc: QMAKE_CXXFLAGS += /utf-8 /W3
target.path = $$PREFIX/bin
isEmpty(PREFIX): target.path = /usr/local/bin
INSTALLS += target

DESKTOP_VERSION = $$(CODEXBAR_DESKTOP_VERSION)
isEmpty(DESKTOP_VERSION): DESKTOP_VERSION = 0.1.0
DEFINES += CODEXBAR_DESKTOP_VERSION=\\\"$$DESKTOP_VERSION\\\"

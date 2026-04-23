QT       += core gui widgets

win32 {
    LIBS += -luser32 -lkernel32 -lpsapi -liphlpapi -lws2_32
}

CONFIG += c++11

TARGET = DesktopClock
TEMPLATE = app
RC_ICONS    = DesktopClock.ico

SOURCES += \
    main.cpp \
    DesktopClock.cpp \
    SettingsDialog.cpp

HEADERS += \
    DesktopClock.h \
    SettingsDialog.h

msvc {
    QMAKE_CFLAGS += /utf-8
    QMAKE_CXXFLAGS += /utf-8
}
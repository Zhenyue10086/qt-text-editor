QT += core gui widgets network

CONFIG += c++17
TEMPLATE = app
TARGET = chatserver

INCLUDEPATH += $$PWD/../chatcommon
DEPENDPATH += $$PWD/../chatcommon
LIBS += -L$$OUT_PWD/../chatcommon/release -lchatcommon
PRE_TARGETDEPS += $$OUT_PWD/../chatcommon/release/libchatcommon.a

win32-g++ {
    QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8
}

SOURCES += \
    main.cpp \
    serverwindow.cpp \
    chatserver.cpp \
    clientsession.cpp \
    logthread.cpp

HEADERS += \
    serverwindow.h \
    chatserver.h \
    clientsession.h \
    logthread.h

win32:RC_ICONS = ../icons/chatserver.ico

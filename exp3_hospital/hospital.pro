QT       += core gui widgets sql

CONFIG   += c++17
TEMPLATE  = app
TARGET    = hospital

# 源文件统一使用 UTF-8，避免 Windows 下中文乱码
win32-g++ {
    QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8
}

SOURCES += \
    main.cpp \
    database.cpp \
    mainwindow.cpp \
    loginpage.cpp \
    homepage.cpp \
    patientpage.cpp \
    patientdialog.cpp \
    sexdelegate.cpp \
    doctorpage.cpp \
    departmentpage.cpp \
    historypage.cpp

HEADERS += \
    database.h \
    mainwindow.h \
    loginpage.h \
    homepage.h \
    patientpage.h \
    patientdialog.h \
    sexdelegate.h \
    doctorpage.h \
    departmentpage.h \
    historypage.h

# 数据库建表与初始化脚本（作为资料随程序发布）
DISTFILES += schema.sql

win32:RC_ICONS = AppIcon.ico

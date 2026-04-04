QT       += core gui widgets serialport charts sql
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

TARGET = ClashRoom
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    serialmanager.cpp \
    dashboardwidget.cpp \
    controlwidget.cpp \
    chartwidget.cpp \
    schedulewidget.cpp \
    datamodel.cpp

HEADERS += \
    mainwindow.h \
    serialmanager.h \
    dashboardwidget.h \
    controlwidget.h \
    chartwidget.h \
    schedulewidget.h \
    datamodel.h

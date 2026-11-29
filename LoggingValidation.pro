QT += widgets

CONFIG += c++17 console
CONFIG -= app_bundle

TARGET = LoggingValidation
TEMPLATE = app

SOURCES += \
    main.cpp \
    logger.cpp \
    invariants.cpp \
    recordmodel.cpp \
    logviewer.cpp \
    mainwindow.cpp

HEADERS += \
    logger.h \
    invariants.h \
    record.h \
    recordmodel.h \
    logviewer.h \
    mainwindow.h

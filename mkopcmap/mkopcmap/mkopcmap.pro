TEMPLATE = app
CONFIG += console
CONFIG -= app_bundle
CONFIG -= qt

LIBS += -L ../NewT -lNewT -lrt
INCLUDEPATH += ../../NewT
include(../../QtCommon.pri)

SOURCES += main.cpp

include(deployment.pri)
qtcAddDeployment()


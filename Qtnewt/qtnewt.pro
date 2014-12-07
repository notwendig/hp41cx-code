#-------------------------------------------------
#
# Project created by QtCreator 2014-10-31T10:06:34
#
#-------------------------------------------------

QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

LIBS += -L ../NewT -lNewT -lrt
TARGET = qtnewt
TEMPLATE = app
INCLUDEPATH += ../NewT

include(../QtCommon.pri)

SOURCES += main.cpp\
	HP41.cpp \
	HP41TextDisplay.cpp \
	qtio.cpp \
    HP41CXLabel.cpp

HEADERS  += \
	HP41.h \
	HP41TextDisplay.h \
	qtio.h

FORMS    += \
	qtio.ui

OTHER_FILES += \
	QtNewT.doxyfile \
	../README.TXT \
	../roms/XFUNS5-2D.HEX \
	../roms/XFUNS3-2D.HEX \
	../roms/TIME-2C.HEX \
	../roms/README.TXT \
	../roms/NUTCX.HEX

RESOURCES += \
	../resources/resources.qrc

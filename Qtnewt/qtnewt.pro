#-------------------------------------------------
#
# Project created by QtCreator 2014-10-31T10:06:34
#
#-------------------------------------------------

QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
<<<<<<< HEAD
CONFIG += debug_and_release
=======

>>>>>>> 15d900e505432ac7d47fe3e5e075140878d981b2
LIBS += -lNewT
TARGET = qtnewt
TEMPLATE = app
INCLUDEPATH += ../NewT

DESTDIR =$(HOME)/bin

DEFINES += VERSION=1.0.3


include(../QtCommon.pri)

LIBS += -L $(HOME)/lib -lrt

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

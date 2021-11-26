#-------------------------------------------------
#
# Project created by QtCreator 2014-10-31T10:06:34
#
#-------------------------------------------------

QT       += core gui dbus

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
CONFIG += debug_and_release

LIBS += -lNewT
TARGET = qtnewt
TEMPLATE = app
INCLUDEPATH += ../NewT
DESTDIR =$(HOME)/bin
VERSION =1.0.4
HP41ROM =$(HOME)/.qtnewt_rom

include(../QtCommon.pri)

HPROM.depends = ../roms/NUTCX.HEX ../roms/XFUNS3-2D.HEX ../roms/TIME-2C.HEX ../roms/XFUNS5-2D.HEX
HPROM.target = $$HP41ROM
HPROM.commands = cat $$HPROM.depends > $$HPROM.target

QMAKE_EXTRA_TARGETS += HPROM

PRE_TARGETDEPS =  $$HP41ROM

LIBS += -L $(HOME)/lib -lrt

SOURCES += main.cpp\
	HP41.cpp \
	HP41TextDisplay.cpp \
	qtio.cpp \
	HP41CXLabel.cpp \
	ttt.cpp

HEADERS  += \
	HP41.h \
	HP41TextDisplay.h \
	qtio.h \
    main.h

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

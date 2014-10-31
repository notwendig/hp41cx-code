#-------------------------------------------------
#
# Project created by QtCreator 2014-10-31T10:06:34
#
#-------------------------------------------------

QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

QMAKE_CXXFLAGS += -std=gnu++11 -Wno-unused-parameter -DTKEYFAKE

LIBS += -L ../NewT -lNewT
TARGET = qtnewt
TEMPLATE = app
INCLUDEPATH += ../NewT

SOURCES += main.cpp\
	HP41.cpp \
	HP41TextDisplay.cpp \
	qtio.cpp

HEADERS  += \
	HP41.h \
	HP41TextDisplay.h \
	qtio.h

FORMS    += \
	qtio.ui

OTHER_FILES += \
	hp41_rom \
	QtNewT.doxyfile

RESOURCES += \
	../resources/resources.qrc

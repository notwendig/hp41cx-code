#-------------------------------------------------
#
# Project created by QtCreator 2014-10-31T10:32:51
#
#-------------------------------------------------

QT       += core gui

include(../QtCommon.pri)
QMAKE_CXXFLAGS += -DTKEYFAKE

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = qtnsim
TEMPLATE = app
INCLUDEPATH += ../nsim-0.61
LIBS += -L ../nsim -lnsim

SOURCES +=   \
	hpnsim.cpp \
	qtio.cpp \
	qtnsim.cpp

HEADERS  += \
	hpnsim.h \
	qtio.h \
	ui_qtio.h

FORMS    += \
	qtio.ui

OTHER_FILES += \
	Qtnsim.doxyfile

RESOURCES += \
	../resources/resources.qrc

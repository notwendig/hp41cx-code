#-------------------------------------------------
#
# Project created by QtCreator 2014-10-31T09:39:00
#
#-------------------------------------------------

VERSION=1.0.3


TEMPLATE = lib
CONFIG += sharedlib debug_and_release
DEFINES +=
DESTDIR =~/lib
TARGET = NewT

include(../QtCommon.pri)

SOURCES += \
	NewTCore.cpp \
	NewTPeriphery.cpp \
	NutRegister.cpp \
	register.cpp \
	NewTPhineas.cpp \
	NewTDis.cpp

HEADERS += \
	NewTCore.h \
	NewTPeriphery.h \
	NutRegister.h \
	register.h \
	NewTPhineas.h
unix {
	target.path = $(HOME)/lib
	INSTALLS += target
}

OTHER_FILES += \
	libNewT.doxyfile \
	../QtCommon.pri \
	../README.TXT

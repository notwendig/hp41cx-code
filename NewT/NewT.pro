#-------------------------------------------------
#
# Project created by QtCreator 2014-10-31T09:39:00
#
#-------------------------------------------------


TARGET = NewT
TEMPLATE = lib
CONFIG += staticlib

include(../QtCommon.pri)

SOURCES += \
	NewTCore.cpp \
	NewTPeriphery.cpp \
	NewTRom.cpp \
	NewTRom_test.cpp \
	NutRegister.cpp \
	register.cpp \
    NewTPhineas.cpp \
    NewTDis.cpp

HEADERS += \
	NewTCore.h \
	NewTPeriphery.h \
	NewTRom.h \
	NutRegister.h \
	register.h \
    NewTPhineas.h
unix {
	target.path = $(HOME)/lib
	INSTALLS += target
}

OTHER_FILES += \
	libNewT.doxyfile \
	../QtCommon.pri

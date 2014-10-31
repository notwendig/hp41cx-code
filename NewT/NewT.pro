#-------------------------------------------------
#
# Project created by QtCreator 2014-10-31T09:39:00
#
#-------------------------------------------------


TARGET = NewT
TEMPLATE = lib
CONFIG += staticlib

QMAKE_CXXFLAGS += -std=gnu++11 -Wno-unused-parameter -DTKEYFAKE

SOURCES += \
	NewTCore.cpp \
	NewTPeriphery.cpp \
	NewTRam.cpp \
	NewTRam_test.cpp \
	NewTRom.cpp \
	NewTRom_test.cpp \
	NutRegister.cpp \
	register.cpp

HEADERS += \
	NewTCore.h \
	NewTPeriphery.h \
	NewTRam.h \
	NewTRom.h \
	NutRegister.h \
	register.h
unix {
	target.path = $(HOME)/lib
	INSTALLS += target
}

OTHER_FILES += \
	libNewT.doxyfile

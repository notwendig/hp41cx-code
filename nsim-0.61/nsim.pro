#-------------------------------------------------
#
# Project created by QtCreator 2014-10-31T09:54:35
#
#-------------------------------------------------

QMAKE_CXXFLAGS += -std=gnu++11 -Wno-unused-parameter

TARGET = nsim
TEMPLATE = lib
CONFIG += staticlib

SOURCES += \
    hplcd.cpp \
    hpram.cpp \
    hprom.cpp \
    ifpf.cpp \
    ifpf_test.cpp \
    nsim.cpp \
    phineas.cpp

HEADERS += \
    hplcd.h \
    hpram.h \
    hprom.h \
    ifpf.h \
    nsim.h \
    phineas.h
unix {
	target.path = /usr/lib
	INSTALLS += target
}

OTHER_FILES += \
    COPYING \
    hp41_rom \
    NEWS \
    nsim.pro.user \
    README \
    qtnsim.cfg

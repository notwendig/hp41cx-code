
# Global overall settings
#########################

QMAKE_CXXFLAGS += -std=gnu++11 -Wno-unused-parameter
COPYRIGHT  += "(c) 2014 by J.Sivers <JSievers@NadiSoft.de>"
STRVERSION += $(VERSION)

#
# TKEYFAKE
# OPCTRACE
# REGTRACE

CONFIG(debug, debug|release){
DEFINES += BUILD=DEBUG DEBUG=1 RELEASE=0 TKEYFAKE OPCTRACE REGTRACE
TARGET = $$join(TARGET,,,d)
LIBS = $$join(LIBS,,,d)
}

CONFIG(release, debug|release){
DEFINES += BUILD=RELEASE
}

SOURCES +=

DEFINES += COPYRIGHT="$(COPYRIGHT)" STRVERSION=


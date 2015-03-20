
# Global overall settings
#########################

QMAKE_CXXFLAGS += -std=gnu++11 -Wno-unused-parameter
COPYRIGHT  ='\\\"GPL v3 (c) 2014 by J.W.Sievers <JSievers@NadiSoft.de>\\\"'

#
# TKEYFAKE
# OPCTRACE	Trace execution of opcodes
# REGTRACE	Treca register on opcodes
# DISASS	Disassemble on runtime

CONFIG(debug, debug|release){
DEFINES += BUILD=DEBUG DEBUG=1 RELEASE=0 #DISASS
TARGET = $$join(TARGET,,,d)
LIBS = $$join(LIBS,,,d)
STRVERSION =\\\"V$$VERSION-dbg\\\"
}

CONFIG(release, debug|release){
DEFINES += BUILD=RELEASE DEBUG=0 RELEASE=1
STRVERSION =\\\"V$$VERSION\\\"
}

SOURCES +=

DEFINES += COPYRIGHT=\"$$COPYRIGHT\" STRVERSION=\"$$STRVERSION\"


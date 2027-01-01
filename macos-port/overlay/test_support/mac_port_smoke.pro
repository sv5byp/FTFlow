QT += widgets
CONFIG += console c++11
CONFIG -= app_bundle
QMAKE_MACOSX_DEPLOYMENT_TARGET = 15.0
QMAKE_CXXFLAGS += -pedantic-errors
SOURCES += mac_port_smoke.cpp
TARGET = MacPortSmoke

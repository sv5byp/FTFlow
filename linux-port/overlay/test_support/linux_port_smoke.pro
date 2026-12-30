QT += widgets
CONFIG += console c++11
CONFIG -= app_bundle
QMAKE_CXXFLAGS += -pedantic-errors
SOURCES += linux_port_smoke.cpp
TARGET = linux_port_smoke

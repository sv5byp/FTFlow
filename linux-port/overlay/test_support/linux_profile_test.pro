QT += core
QT -= gui
CONFIG += console c++11
CONFIG -= app_bundle
QMAKE_CXXFLAGS += -pedantic-errors
TEMPLATE = app
TARGET = LinuxProfileTest
SOURCES += linux_profile_test.cpp

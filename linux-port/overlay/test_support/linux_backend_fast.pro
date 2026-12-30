QT += widgets
CONFIG += console c++11
CONFIG -= app_bundle
DEFINES += FTFLOW_TRANSPORT_FAST
SOURCES += linux_io_main.cpp
LIBS += -lasound -lpulse -lutil
TARGET = LinuxBackendFast

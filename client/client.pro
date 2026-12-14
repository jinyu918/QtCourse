QT += widgets network
CONFIG += c++11
TARGET = ChatClient
TEMPLATE = app
INCLUDEPATH += ../common
SOURCES += main.cpp clientwindow.cpp chatclient.cpp ../common/protocol.cpp
HEADERS += clientwindow.h chatclient.h ../common/protocol.h

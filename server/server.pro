QT += widgets network
CONFIG += c++11
TARGET = ChatServer
TEMPLATE = app
INCLUDEPATH += ../common
SOURCES += main.cpp serverwindow.cpp chatserver.cpp ../common/protocol.cpp
HEADERS += serverwindow.h chatserver.h ../common/protocol.h

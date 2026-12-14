QT += testlib network widgets
CONFIG += testcase console c++11
TARGET = ChatTests
TEMPLATE = app
INCLUDEPATH += ../common ../server
SOURCES += chat_test.cpp ../common/protocol.cpp ../server/chatserver.cpp
HEADERS += ../common/protocol.h ../server/chatserver.h

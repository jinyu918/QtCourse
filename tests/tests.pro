QT += testlib network widgets
CONFIG += testcase console c++11
TARGET = ChatTests
TEMPLATE = app
INCLUDEPATH += ../common
SOURCES += chat_test.cpp ../common/protocol.cpp
HEADERS += ../common/protocol.h

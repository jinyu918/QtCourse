QT += testlib network widgets
CONFIG += testcase console c++11
TARGET = ChatTests
TEMPLATE = app
INCLUDEPATH += ../common ../server ../client
SOURCES += chat_test.cpp ../common/protocol.cpp ../server/chatserver.cpp ../client/chatclient.cpp \
    ../server/serverwindow.cpp ../client/clientwindow.cpp
HEADERS += ../common/protocol.h ../server/chatserver.h ../client/chatclient.h \
    ../server/serverwindow.h ../client/clientwindow.h

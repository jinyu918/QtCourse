QT += widgets sql network
CONFIG += c++17
TARGET = Clinic
TEMPLATE = app

msvc: QMAKE_CXXFLAGS += /utf-8

SOURCES += src/main.cpp src/database.cpp src/accounts.cpp src/window.cpp
HEADERS += src/database.h src/accounts.h src/window.h
RESOURCES += src/clinic.qrc
